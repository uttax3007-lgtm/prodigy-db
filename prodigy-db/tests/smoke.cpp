#include "prodigy/database.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
int main(){
 auto root=std::filesystem::temp_directory_path()/"prodigy_db_smoke";
 std::filesystem::remove_all(root);
 prodigy::Database db(root);
 assert(db.execute("CREATE DATABASE test")=="Database created: test");
 db.execute("USE test");
 db.execute("CREATE TABLE people (id INTEGER PRIMARY KEY, name TEXT NOT NULL)");
 assert(db.execute("INSERT INTO people VALUES (1, 'Ada')")=="1 row inserted.");
 auto out=db.execute("SELECT * FROM people");
 assert(out.find("Ada")!=std::string::npos);
 db.execute("UPDATE people SET name = 'Grace' WHERE id = 1");
 assert(db.execute("SELECT name FROM people WHERE id = 1").find("Grace")!=std::string::npos);
 db.execute("DELETE FROM people WHERE id = 1");
 assert(db.execute("SELECT * FROM people").find("0 row(s)")!=std::string::npos);
 std::filesystem::remove_all(root);
 std::cout<<"Smoke tests passed\n";
}
