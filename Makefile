all: wordle_advisor

clean:
	rm -f wordle_advisor

wordle_advisor: wordle_advisor.C
	g++ -Wall -o wordle_advisor wordle_advisor.C

install:
	./tools/install


