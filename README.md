# Chat Client-Server Project 

## Task 1:
### Introduction

This project is part of the Internet of Things (IoT) coursework, focusing on building a UDP-based chat server capable of handling multiple client connections, direct messaging, and server exit commands. The server is designed to wait for incoming messages and handle them according to the chat protocol defined in `chat.hpp`.

### Getting Started

#### Prerequisites

- C++ development environment 
- Git for cloning the repository

#### Setup Instructions

1. **Clone the Project:** Begin by cloning the repository to your local machine or development environment. Use the following command, being cautious with URL formatting if copying from a PDF:
git clone https://gitlab.uwe.ac.uk/br-gaster/iot_ws2_part2

2. **Navigate to the Project Directory:** Change into the project directory where you'll find the `Makefile`, `chat_client.cpp`, `chat_server.cpp`, and `README.md` files.

### Project Structure

- **Makefile:** For compiling the server and client applications.
- **chat_client.cpp:** The client application code.
- **chat_server.cpp:** The server application code. This file will need to be edited to implement missing functionalities.
- **README.md:** This file, explaining project setup and implementation tasks.

### Implementation Tasks

Your main task is to implement missing functionalities in the `chat_server.cpp` file. Focus on the following functions:

- `handle_join`: Manage new client join requests.
- `handle_directmessage`: Enable direct messaging between clients.
- `handle_exit`: Handle requests to shut down the server.

Each function should process messages according to the chat protocol, with details provided in `chat.hpp`.

#### Key Functionalities to Implement

- **User Registration**: Handle new user registrations, ensuring unique usernames.
- **Direct Messaging**: Implement direct messaging between users, handling errors for non-existent users.
- **Broadcasting**: Broadcast messages to all connected users, excluding the sender.
- **User Listing**: Send a list of all online users upon request.
- **Server Exit**: Process server shutdown commands, terminating all active connections.

### Compilation and Running

Use the `Makefile` to compile both the server and client applications:
make



Thoroughly test each implemented functionality using the client application. Ensure that messages are correctly handled according to the protocol and that the server can manage multiple concurrent client connections.

 ## Task 2:


### Overview

This section of the project involves completing the client side of the chat application. The client is designed to manage two key tasks concurrently: sending messages to and receiving messages from the server, and interacting with the user interface. This is achieved by utilizing separate threads for handling UI messages and server messages, ensuring that neither process blocks the other.

### Getting Started

#### Prerequisites

- Ensure you have followed the setup instructions from Task 1 to set up your development environment.
- Understanding of C++ threads, sockets, and the custom chat protocol as defined in `chat.hpp`.

#### Key Components

- **chat_client.cpp:** Contains the source code for the chat client, including thread initialization for handling UI and server messages.
- **chat.hpp & gui.hpp:** Provide the necessary definitions for message types and GUI interactions.
- **util.hpp:** Includes utility functions such as `string_to_int` for command conversion.

### Implementation Details

#### Threads and Channels

Upon initialization, the client sets up two key threads:

- **GUI Thread:** Handles interactions with the user interface, allowing the user to send messages and commands to the server.
- **Receiver Thread:** Listens for messages from the server and processes them accordingly.

Communication between these threads and the main thread is facilitated by channels, safe for concurrent use across threads. These channels act as queues, enabling message passing between the UI, the receiver thread, and the server.

#### Client Setup and Main Loop

1. **Join Request:** The client sends a `JOIN` message to the server and waits for a `JACK` response before proceeding.
2. **Thread Initialization:** The GUI and receiver threads are initialized along with their respective channels.
3. **Message Handling:** The main loop waits for messages from the GUI and processes them based on the command type. It also listens for messages from the server via the receiver thread and updates the UI accordingly.

#### Functionality to Implement

- **Direct Messaging and Broadcasting:** Utilize the `to_type` function to handle different message types from the UI. Implement the logic for sending direct messages (`dm`) and broadcasting messages (`bc`) to other users.
- **List, Leave, and Exit Commands:** Implement additional commands allowing users to list all users, leave the chat, or exit the application.
- **Server Message Processing:** In the receiver thread function, add logic to handle different types of messages from the server, such as broadcast messages, direct messages, and system commands like `LIST`, `LEAVE`, `EXIT`, and `ERROR`.

### Compilation and Running

Follow the compilation steps provided in Task 1's README, ensuring you replace any placeholders with the actual IP address and port number for the server and your chosen username.

### Testing

Thoroughly test the client's functionality by connecting to the server, sending various types of messages, and observing the responses and updates in the UI. Use multiple client instances to test direct messaging and broadcasting functionalities.

### Debugging

To debug the client application, especially when using the GUI, redirect `stderr` output to a file using `2> debug.log`. This allows for real-time logging and easier troubleshooting.

```c++
/opt/iot/bin/chat_client "192.168.1.11" 1020 user2 2> debug.log
tail -f debug.log
