#!/bin/bash

echo "===== OS Project: Parallel Log Analysis ====="

# Create logs directory
mkdir -p logs
echo "Generating log files..."

WORDS=("error" "failure" "timeout" "success" "warning")

for i in {1..10}
do
  for j in {1..5000}
  do
    echo ${WORDS[$RANDOM % 5]} >> logs/log$i.txt
  done
done

echo "Compiling C++ program..."
g++ os_project.cpp -o os_project -pthread

if [ $? -ne 0 ]; then
  echo "Compilation Failed!"
  exit 1
fi

echo "Running program..."
time ./os_project

echo "Execution completed."
echo "Result saved in result.txt"
