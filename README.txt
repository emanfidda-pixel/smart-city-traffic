# Smart City Navigation and Traffic Management Website

A modern HTML/CSS/JavaScript frontend connected to a C++ HTTP backend. The C++ backend implements the DSA structures and algorithms from the project proposal.

## Included features
- City map represented as a graph (adjacency list)
- Dijkstra shortest route
- BFS and DFS graph traversal
- Singly linked list for road reports, saved to `data/reports.txt`
- Doubly linked list for navigation history
- Stack for undoing the latest route
- Circular linked list for traffic signal rotation
- Circular array queue for normal vehicles
- Binary max-heap priority queue for emergency vehicles
- Binary Search Tree for location ID search
- Hash table with separate chaining for location name search
- Sorting and binary search demonstration
- HTML/CSS/JavaScript responsive dashboard

## Requirements
- Windows: MinGW-w64 g++ (Dev-C++ may include it)
- Or Linux/macOS: g++
- A modern browser

## Windows setup (MinGW / Dev-C++)
1. Extract the ZIP file into a folder.
2. Open Command Prompt in the extracted `SmartCityWebsite` folder.
3. Create the data folder if it does not exist:
   `mkdir data`
4. Compile:
   `g++ -std=c++11 server.cpp -o server.exe -lws2_32`
5. Start the backend:
   `server.exe`
6. Keep the terminal window open. It should say:
   `Smart City C++ backend running at http://localhost:8080`
7. Open this address in Chrome:
   `http://localhost:8080`

## Linux setup
From the project folder:
```bash
mkdir -p data
g++ -std=c++11 server.cpp -o server
./server
```
Open `http://localhost:8080`.

## Important
- Keep the `public` and `data` folders beside the compiled server executable.
- Do not open `public/index.html` directly as a file. Open it through `http://localhost:8080` so JavaScript can call the C++ API.
- Stop the server with Ctrl+C.
- If port 8080 is busy, close the other application using it.
- Reports are saved in `data/reports.txt`.
- Vehicle queues, emergency queue, signals and navigation history are in memory and reset when the server restarts.
- This is a simulated academic project, not a live city traffic control system.
- The map is a schematic view of the sample city graph, not a live geographic map.
