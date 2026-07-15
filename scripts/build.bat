REM
REM this builds the test main.cpp not the lib itself
REM
clang -c external/sqlite3/sqlite3.c -o sqlite3.o -Iexternal/sqlite3
clang++ -std=c++20 -I. -Iexternal/sqlite3 -o test.exe main.cpp sqlite3.o -lws2_32