
CXX = g++
CXXFLAGS = -O3 -pthread -Wall

# Targets
all: task1 task2 task3

task1: 23i-0530-A-TASK1-V1.cpp 23i-0530-A-TASK1-V2.cpp 23i-0530-A-TASK1-V3.cpp
	$(CXX) $(CXXFLAGS) 23i-0530-A-TASK1-V1.cpp -o t1v1
	$(CXX) $(CXXFLAGS) 23i-0530-A-TASK1-V2.cpp -o t1v2
	$(CXX) $(CXXFLAGS) 23i-0530-A-TASK1-V3.cpp -o t1v3

task2: 23i-0530-A-TASK2-V1.cpp 23i-0530-A-TASK2-V2.cpp 23i-0530-A-TASK2-V3.cpp
	$(CXX) $(CXXFLAGS) 23i-0530-A-TASK2-V1.cpp -o t2v1
	$(CXX) $(CXXFLAGS) 23i-0530-A-TASK2-V2.cpp -o t2v2
	$(CXX) $(CXXFLAGS) 23i-0530-A-TASK2-V3.cpp -o t2v3

task3: 23i-0530-A-TASK3-V1.cpp 23i-0530-A-TASK3-V2.cpp 23i-0530-A-TASK3-V3.cpp
	$(CXX) $(CXXFLAGS) 23i-0530-A-TASK3-V1.cpp -o t3v1
	$(CXX) $(CXXFLAGS) 23i-0530-A-TASK3-V2.cpp -o t3v2
	$(CXX) $(CXXFLAGS) 23i-0530-A-TASK3-V3.cpp -o t3v3

clean:
	rm -f t1v1 t1v2 t1v3 t2v1 t2v2 t2v3 t3v1 t3v2 t3v3
