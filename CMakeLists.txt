cmake_minimum_required(VERSION 3.10)
project(SchedulingAlgos)

set(CMAKE_CXX_STANDARD 11)

add_executable(SchedulingAlgos
        main.cpp
        Queue.cpp
        PriorityQueue.cpp
        Scheduler.cpp
)

# Optional: list headers for IDE visibility
target_sources(SchedulingAlgos PRIVATE
        Process.h
        Queue.h
        PriorityQueue.h
        Scheduler.h
)