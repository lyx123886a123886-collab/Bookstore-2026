CXX = g++
CXXFLAGS = -std=c++17 -g -O1 -Wall -Wextra -fsanitize=address,undefined -fno-omit-frame-pointer

ifeq ($(OS),Windows_NT)
CXXFLAGS := -std=c++17 -g -O1 -Wall -Wextra

%: %.exe FORCE
	@echo Built $<

%.exe: %.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

.PHONY: FORCE
FORCE:
else
%: %.cpp
	clang-tidy $< -- -std=c++17
	$(CXX) $(CXXFLAGS) $< -o $@
endif
