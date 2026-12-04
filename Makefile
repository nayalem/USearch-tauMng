CXX = g++
CXXFLAGS = -std=c++17 -O3 -Iinclude

benchmark.exe: cpp/benchmark_tau.cpp include/usearch/tau_mng.hpp include/usearch/index_bridge.hpp
	$(CXX) $(CXXFLAGS) cpp/benchmark_tau.cpp -o benchmark.exe