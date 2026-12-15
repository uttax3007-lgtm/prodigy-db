#include "prodigy/sql.hpp"
#include <cctype>
#include <stdexcept>

namespace prodigy {
std::vector<Token> tokenize(const std::string& s) {
    std::vector<Token> out; int line=1,col=1; std::size_t i=0;
    while(i<s.size()) {
        char c=s[i];
        if(c=='\n'){++line;col=1;++i;continue;}
        if(std::isspace(static_cast<unsigned char>(c))){++i;++col;continue;}
        if(c=='-' && i+1<s.size() && s[i+1]=='-'){while(i<s.size()&&s[i]!='\n'){++i;++col;}continue;}
        int start=col, ln=line;
        if(c=='\'' || c=='"') {
            char q=c; ++i;++col; std::string v;
            while(i<s.size() && s[i]!=q) {
                if(s[i]=='\\' && i+1<s.size()){++i;++col;v+=s[i++];++col;}
                else {if(s[i]=='\n'){++line;col=0;}v+=s[i++];++col;}
            }
            if(i==s.size()) throw std::runtime_error("SQL syntax error at "+std::to_string(ln)+":"+std::to_string(start)+": unterminated string");
            ++i;++col;out.push_back({v,ln,start,true});continue;
        }
        if(std::isalnum(static_cast<unsigned char>(c))||c=='_'||c=='.') {
            std::string v; while(i<s.size()&&(std::isalnum(static_cast<unsigned char>(s[i]))||s[i]=='_'||s[i]=='.')){v+=s[i++];++col;}
            out.push_back({v,ln,start,false});continue;
        }
        std::string op(1,c);++i;++col;
        if(i<s.size() && (op=="<"||op==">"||op=="!") && s[i]=='='){op+=s[i++];++col;}
        else if(op=="<"&&i<s.size()&&s[i]=='>'){op+=s[i++];++col;}
        out.push_back({op,ln,start,false});
    }
    return out;
}
std::vector<std::string> splitStatements(const std::string& s) {
    std::vector<std::string> r; std::string cur; char quote=0; bool comment=false;
    for(std::size_t i=0;i<s.size();++i){char c=s[i];
        if(comment){if(c=='\n')comment=false;else continue;}
        if(!quote&&c=='-'&&i+1<s.size()&&s[i+1]=='-'){comment=true;++i;continue;}
        if((c=='\''||c=='"')&&(i==0||s[i-1]!='\\')) quote=quote?(quote==c?0:quote):c;
        if(c==';'&&!quote){if(cur.find_first_not_of(" \t\r\n")!=std::string::npos)r.push_back(cur);cur.clear();}
        else cur+=c;
    }
    if(cur.find_first_not_of(" \t\r\n")!=std::string::npos)r.push_back(cur);
    return r;
}
}
