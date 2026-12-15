#include "prodigy/database.hpp"
#include "prodigy/sql.hpp"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cctype>
#include <chrono>
#include <stdexcept>

namespace fs=std::filesystem;
namespace prodigy {
namespace {
std::string upper(std::string s){for(char& c:s)c=static_cast<char>(std::toupper(static_cast<unsigned char>(c)));return s;}
bool eq(const std::string&a,const std::string&b){return upper(a)==upper(b);}
std::string encode(const std::string&s){std::ostringstream o;for(unsigned char c:s){if(c=='%'||c=='\t'||c=='\n'||c=='\r'){o<<'%'<<std::hex<<std::setw(2)<<std::setfill('0')<<(int)c<<std::dec;}else o<<c;}return o.str();}
std::string decode(const std::string&s){std::string o;for(std::size_t i=0;i<s.size();++i){if(s[i]=='%'&&i+2<s.size()){unsigned v=0;std::istringstream in(s.substr(i+1,2));in>>std::hex>>v;o+=static_cast<char>(v);i+=2;}else o+=s[i];}return o;}
std::vector<std::string> splitTabs(const std::string&s){std::vector<std::string>v;std::stringstream ss(s);std::string x;while(std::getline(ss,x,'\t'))v.push_back(decode(x));return v;}
std::string join(const std::vector<std::string>&v){std::string s;for(std::size_t i=0;i<v.size();++i){if(i)s+='\t';s+=encode(v[i]);}return s;}
std::uint64_t hashText(const std::string&s){std::uint64_t h=1469598103934665603ULL;for(unsigned char c:s){h^=c;h*=1099511628211ULL;}return h;}
bool truth(const std::string&s){return !eq(s,"NULL");}
}
Database::Database(fs::path root):root_(std::move(root)){fs::create_directories(root_);}
fs::path Database::dbPath()const{return root_/currentDb_;}
fs::path Database::tablePath(const std::string&t)const{return dbPath()/"tables"/(t+".pdt");}
std::vector<Column> Database::loadSchema(const std::string&t)const{
 std::ifstream f(tablePath(t));if(!f)throw std::runtime_error("Table does not exist: "+t);
 std::string magic;std::getline(f,magic);if(magic!="PRODIGY_TABLE 1")throw std::runtime_error("Unsupported or corrupt table header");
 std::vector<Column> c;std::string line;while(std::getline(f,line)){if(line=="--ROWS--")break;auto v=splitTabs(line);if(v.size()!=6)throw std::runtime_error("Corrupt schema metadata");Column x;x.name=v[0];x.type=v[1];x.notNull=v[2]=="1";x.primaryKey=v[3]=="1";x.unique=v[4]=="1";if(v[5]!="~")x.defaultValue=v[5];c.push_back(x);}return c;
}
std::vector<Row> Database::loadRows(const std::string&t,const std::vector<Column>&c)const{
 std::ifstream f(tablePath(t));std::string line;while(std::getline(f,line)&&line!="--ROWS--"){}std::vector<Row> rows;
 while(std::getline(f,line)){auto p=line.rfind('\t');if(p==std::string::npos)throw std::runtime_error("Corrupt row");std::string payload=line.substr(0,p);std::uint64_t expected=0;try{expected=std::stoull(line.substr(p+1));}catch(...){throw std::runtime_error("Corrupt row checksum");}if(hashText(payload)!=expected)throw std::runtime_error("Corrupt row checksum in "+t);auto r=splitTabs(payload);if(r.size()!=c.size())throw std::runtime_error("Corrupt row width");rows.push_back(std::move(r));}
 return rows;
}
void Database::saveTable(const std::string&t,const std::vector<Column>&c,const std::vector<Row>&rows)const{
 fs::create_directories(tablePath(t).parent_path());auto tmp=tablePath(t);tmp+=".tmp";std::ofstream f(tmp,std::ios::trunc);if(!f)throw std::runtime_error("Cannot write table file");
 f<<"PRODIGY_TABLE 1\n";for(auto&x:c)f<<join({x.name,x.type,x.notNull?"1":"0",x.primaryKey?"1":"0",x.unique?"1":"0",x.defaultValue?*x.defaultValue:"~"})<<"\n";f<<"--ROWS--\n";
 for(auto&r:rows){auto p=join(r);f<<p<<'\t'<<hashText(p)<<"\n";}f.flush();if(!f)throw std::runtime_error("Failed writing table");f.close();std::error_code ec;fs::rename(tmp,tablePath(t),ec);if(ec){fs::remove(tablePath(t),ec);ec.clear();fs::rename(tmp,tablePath(t),ec);if(ec)throw std::runtime_error("Cannot replace table file: "+ec.message());}
}
std::string Database::execute(const std::string&sql){
 auto t=tokenize(sql);if(t.empty())return "";std::size_t p=0;
 auto take=[&]()->Token{if(p>=t.size())throw std::runtime_error("Unexpected end of SQL");return t[p++];};
 auto need=[&](const std::string&v){auto x=take();if(!eq(x.value,v))throw std::runtime_error("Expected "+v+", got "+x.value);};
 auto ident=[&](){auto x=take();if(x.quoted||x.value.empty()||!std::isalpha((unsigned char)x.value[0])&&x.value[0]!='_')throw std::runtime_error("Expected identifier");return x.value;};
 auto done=[&](){if(p!=t.size())throw std::runtime_error("Unexpected token: "+t[p].value);};
 auto value=[&](){auto x=take();return x.quoted?x.value:(eq(x.value,"NULL")?"NULL":x.value);};
 if(eq(t[p].value,"HELP"))return "Commands: CREATE DATABASE, USE, DROP DATABASE, SHOW DATABASES/TABLES, CREATE/DROP TABLE, DESCRIBE, INSERT, SELECT, UPDATE, DELETE, STATUS, VERSION, EXIT.";
 if(eq(t[p].value,"VERSION"))return "PRODIGY DB 0.1.0 (C++20 educational engine)";
 if(eq(t[p].value,"STATUS"))return "Current database: "+(currentDb_.empty()?"<none>":currentDb_);
 if(eq(t[p].value,"SHOW")){++p;auto what=take();done();if(eq(what.value,"DATABASES")){std::string o="Databases:\n";for(auto&e:fs::directory_iterator(root_))if(e.is_directory())o+="  "+e.path().filename().string()+"\n";return o;}if(eq(what.value,"TABLES")){if(currentDb_.empty())throw std::runtime_error("Select a database with USE");std::string o="Tables:\n";for(auto&e:fs::directory_iterator(dbPath()/"tables"))if(e.path().extension()==".pdt")o+="  "+e.path().stem().string()+"\n";return o;}throw std::runtime_error("Unknown SHOW target");}
 if(eq(t[p].value,"CREATE")&&p+1<t.size()&&eq(t[p+1].value,"DATABASE")){p+=2;auto n=ident();done();auto path=root_/n;if(fs::exists(path))throw std::runtime_error("Database already exists");fs::create_directories(path/"tables");return "Database created: "+n;}
 if(eq(t[p].value,"USE")){++p;auto n=ident();done();if(!fs::exists(root_/n))throw std::runtime_error("Database not found: "+n);currentDb_=n;return "Connected to database: "+n;}
 if(eq(t[p].value,"DROP")&&p+1<t.size()&&eq(t[p+1].value,"DATABASE")){p+=2;auto n=ident();done();if(n==currentDb_)currentDb_.clear();if(!fs::exists(root_/n))throw std::runtime_error("Database not found");fs::remove_all(root_/n);return "Database dropped: "+n;}
 if(currentDb_.empty())throw std::runtime_error("Select a database first using USE database_name");
 if(eq(t[p].value,"CREATE")&&p+1<t.size()&&eq(t[p+1].value,"TABLE")){
  p+=2;auto n=ident();need("(");std::vector<Column> cols;
  while(true){Column c;c.name=ident();c.type=upper(take().value);if(c.type=="VARCHAR"&&p<t.size()&&t[p].value=="("){++p;auto len=take().value;need(")");c.type+="("+len+")";}if(c.type!="INTEGER"&&c.type!="BIGINT"&&c.type!="FLOAT"&&c.type!="DOUBLE"&&c.type!="BOOLEAN"&&c.type!="TEXT"&&c.type.rfind("VARCHAR(",0)!=0)throw std::runtime_error("Unsupported type: "+c.type);
   while(p<t.size()&&!eq(t[p].value,",")&&!eq(t[p].value,")")){if(eq(t[p].value,"PRIMARY")){++p;need("KEY");c.primaryKey=c.notNull=true;}else if(eq(t[p].value,"NOT")){++p;need("NULL");c.notNull=true;}else if(eq(t[p].value,"UNIQUE")){++p;c.unique=true;}else if(eq(t[p].value,"DEFAULT")){++p;c.defaultValue=value();}else throw std::runtime_error("Unknown column constraint: "+t[p].value);}
   cols.push_back(c);if(p<t.size()&&t[p].value==","){++p;continue;}break;
  }need(")");done();if(cols.empty())throw std::runtime_error("Table requires columns");if(fs::exists(tablePath(n)))throw std::runtime_error("Table already exists");saveTable(n,cols,{});return "Table created: "+n;
 }
 if(eq(t[p].value,"DROP")&&p+1<t.size()&&eq(t[p+1].value,"TABLE")){p+=2;auto n=ident();done();if(!fs::exists(tablePath(n)))throw std::runtime_error("Table not found");fs::remove(tablePath(n));return "Table dropped: "+n;}
 if(eq(t[p].value,"DESCRIBE")){++p;auto n=ident();done();auto c=loadSchema(n);std::string o="COLUMN\tTYPE\tNULLABLE\tKEY\n";for(auto&x:c)o+=x.name+"\t"+x.type+"\t"+(x.notNull?"NO":"YES")+"\t"+(x.primaryKey?"PRIMARY":"")+"\n";return o;}
 if(eq(t[p].value,"INSERT")){++p;need("INTO");auto n=ident();auto c=loadSchema(n);std::vector<std::size_t> order;for(std::size_t i=0;i<c.size();++i)order.push_back(i);if(p<t.size()&&t[p].value=="("){++p;order.clear();do{auto name=ident();auto it=std::find_if(c.begin(),c.end(),[&](auto&x){return eq(x.name,name);});if(it==c.end())throw std::runtime_error("Unknown column: "+name);order.push_back((std::size_t)(it-c.begin()));if(p<t.size()&&t[p].value==",")++p;else break;}while(true);need(")");}need("VALUES");need("(");std::vector<std::string> vals;do{vals.push_back(value());if(p<t.size()&&t[p].value==",")++p;else break;}while(true);need(")");done();if(vals.size()!=order.size())throw std::runtime_error("Column/value count mismatch");auto rows=loadRows(n,c);Row r(c.size(),"NULL");for(std::size_t i=0;i<c.size();++i)if(c[i].defaultValue)r[i]=*c[i].defaultValue;for(std::size_t i=0;i<order.size();++i)r[order[i]]=vals[i];for(std::size_t i=0;i<c.size();++i){if(c[i].notNull&&r[i]=="NULL")throw std::runtime_error("NOT NULL constraint failed: "+c[i].name);if(c[i].primaryKey||c[i].unique)for(auto&old:rows)if(old[i]==r[i])throw std::runtime_error("UNIQUE constraint failed: "+c[i].name);}rows.push_back(r);saveTable(n,c,rows);return "1 row inserted.";}
 auto condition=[&](const Row&r,const std::vector<Column>&c,std::size_t&pos)->bool{if(pos>=t.size()||!eq(t[pos].value,"WHERE"))return true;++pos;if(pos+2>=t.size())throw std::runtime_error("Incomplete WHERE condition");auto col=t[pos++].value;auto it=std::find_if(c.begin(),c.end(),[&](auto&x){return eq(x.name,col);});if(it==c.end())throw std::runtime_error("Unknown column: "+col);auto idx=(std::size_t)(it-c.begin());auto op=t[pos++].value;auto rhs=t[pos++].value;auto lhs=r[idx];if(op=="=")return lhs==rhs;if(op=="!="||op=="<>")return lhs!=rhs;try{double a=std::stod(lhs),b=std::stod(rhs);if(op=="<")return a<b;if(op==">")return a>b;if(op=="<=")return a<=b;if(op==">=")return a>=b;}catch(...){}if(op=="<")return lhs<rhs;if(op==">")return lhs>rhs;if(op=="<=")return lhs<=rhs;if(op==">=")return lhs>=rhs;throw std::runtime_error("Unsupported comparison: "+op);};
 if(eq(t[p].value,"SELECT")){++p;std::vector<std::string> projection;if(t[p].value=="*"){projection.push_back("*");++p;}else{do{projection.push_back(ident());if(p<t.size()&&t[p].value==",")++p;else break;}while(true);}need("FROM");auto n=ident();auto c=loadSchema(n);auto rows=loadRows(n,c);std::vector<std::size_t> indexes;if(projection[0]=="*"){for(std::size_t i=0;i<c.size();++i)indexes.push_back(i);}else for(auto&name:projection){auto it=std::find_if(c.begin(),c.end(),[&](auto&x){return eq(x.name,name);});if(it==c.end())throw std::runtime_error("Unknown column: "+name);indexes.push_back((std::size_t)(it-c.begin()));}std::vector<Row> result;for(auto&r:rows){std::size_t q=p;if(condition(r,c,q))result.push_back(r);}if(p<t.size()&&eq(t[p].value,"WHERE"))p+=4;done();std::ostringstream o;for(std::size_t j=0;j<indexes.size();++j){if(j)o<<" | ";o<<c[indexes[j]].name;}o<<"\n";for(auto&r:result){for(std::size_t j=0;j<indexes.size();++j){if(j)o<<" | ";o<<r[indexes[j]];}o<<"\n";}o<<result.size()<<" row(s) returned.";return o.str();}
 if(eq(t[p].value,"UPDATE")){++p;auto n=ident();auto c=loadSchema(n);need("SET");auto col=ident();auto it=std::find_if(c.begin(),c.end(),[&](auto&x){return eq(x.name,col);});if(it==c.end())throw std::runtime_error("Unknown column: "+col);auto idx=(std::size_t)(it-c.begin());need("=");auto val=value();auto rows=loadRows(n,c);std::size_t count=0;for(auto&r:rows){std::size_t q=p;if(condition(r,c,q)){if(it->notNull&&val=="NULL")throw std::runtime_error("NOT NULL constraint failed");r[idx]=val;++count;}}if(p<t.size()&&eq(t[p].value,"WHERE"))p+=4;done();saveTable(n,c,rows);return std::to_string(count)+" row(s) updated.";}
 if(eq(t[p].value,"DELETE")){++p;need("FROM");auto n=ident();auto c=loadSchema(n);auto rows=loadRows(n,c);std::vector<Row> kept;std::size_t count=0;for(auto&r:rows){std::size_t q=p;if(condition(r,c,q))++count;else kept.push_back(r);}if(p<t.size()&&eq(t[p].value,"WHERE"))p+=4;done();saveTable(n,c,kept);return std::to_string(count)+" row(s) deleted.";}
 throw std::runtime_error("Unsupported SQL statement: "+t[0].value);
}
}
