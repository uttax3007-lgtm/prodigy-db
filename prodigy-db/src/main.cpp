#include "prodigy/database.hpp"
#include "prodigy/sql.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <filesystem>

int main(int argc,char**argv){
    prodigy::Database db; std::string file, initialDb;
    for(int i=1;i<argc;++i){std::string a=argv[i];if(a=="--file"&&i+1<argc)file=argv[++i];else if(a=="--database"&&i+1<argc)initialDb=argv[++i];else if(a=="--help"){std::cout<<"Usage: prodigy [--database NAME] [--file script.sql]\n";return 0;}else{std::cerr<<"Unknown argument: "<<a<<"\n";return 2;}}
    std::cout<<"\n==========================================\n          PRODIGY DB v0.1.0\n       Small Engine. Powerful Data.\n==========================================\n";
    if(!initialDb.empty()){try{std::cout<<db.execute("USE "+initialDb);}catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}}
    auto run=[&](const std::string&input){for(const auto&s:prodigy::splitStatements(input)){try{auto out=db.execute(s);if(!out.empty())std::cout<<out<<"\n";}catch(const std::exception&e){std::cerr<<"Error: "<<e.what()<<"\n";}}};
    if(!file.empty()){std::ifstream f(file);if(!f){std::cerr<<"Cannot open SQL file: "<<file<<"\n";return 1;}std::ostringstream b;b<<f.rdbuf();run(b.str());return 0;}
    std::string line,buffer;std::cout<<"Type HELP; for commands. End SQL statements with semicolons.\n";
    while(true){std::cout<<(buffer.empty()?"prodigy> ":"      ... ");if(!std::getline(std::cin,line))break;if(buffer.empty()&&(line=="exit"||line=="quit"))break;if(line=="clear"){std::cout<<"\033[2J\033[H";continue;}buffer+=line+"\n";auto statements=prodigy::splitStatements(buffer);if(buffer.find(';')!=std::string::npos){run(buffer);buffer.clear();} }
    return 0;
}
