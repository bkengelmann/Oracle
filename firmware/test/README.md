Desktop tests (Linux/macOS, any C compiler):

    cc -O2 -I../src oracle_cli.c ../src/oracle_core.c ../src/oracle_filter.c -lm -o oracle_cli
    ./oracle_cli ../data/model.bin ../data/tokenizer.bin 20 42 0.85
    ./oracle_cli ../data/model.bin ../data/tokenizer.bin 1 42 0.85 "The Seven of Spades has been waiting"

    gcc -O2 -I../src -c ../src/oracle_core.c ../src/oracle_filter.c
    g++ -O2 -std=c++17 -Imock -I../src sim.cpp oracle_core.o oracle_filter.o -lm -o sim
    ORACLE_DATA=../data ./sim      # runs main.cpp with scripted button presses
