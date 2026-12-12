CXX = g++
CXXFLAGS = -std=c++17 -g -O1 -Wall -Wextra -fsanitize=address,undefined -fno-omit-frame-pointer

%: %.cpp
	clang-tidy $< -- -std=c++17
	$(CXX) $(CXXFLAGS) $< -o $@