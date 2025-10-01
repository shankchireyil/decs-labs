#!/bin/bash

# Start your server first

echo "Starting 10 parallel clients..."


# Run 10 clients in parallel
for i in {1..6}; do
    ./pad-client-C "test_commands.txt" &
done

# Wait for all background jobs to complete
wait

echo "All clients completed"