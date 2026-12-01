CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -pthread -Iinclude -MMD -MP

SRCS     = src/rw.cpp src/monitor_rw.cpp src/monitor_fifo.cpp \
           src/verificador.cpp src/control_atomico_rw.cpp
OBJS     = $(SRCS:.cpp=.o)
DEPS     = $(SRCS:.cpp=.d)

.PHONY: all tsan clean

all: rw

rw: $(OBJS)
	$(CXX) $(CXXFLAGS) -o rw $(OBJS)

tsan: $(SRCS)
	$(CXX) -std=c++17 -O1 -g -Wall -Wextra -pthread -fsanitize=thread -Iinclude $(SRCS) -o rw_tsan

src/%.o: src/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

-include $(DEPS)

clean:
	rm -f $(OBJS) $(DEPS) rw rw_tsan