# Chat Client-Server Project 

## Task 1:
### Overview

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
```cpp
void handle_join(
    online_users& users, std::string username, std::string,
    struct sockaddr_in& client_address, uwe::socket& sock, bool& exit_loop) {
    
    if (users.find(username) != users.end()) {
        handle_error(ERR_USER_ALREADY_ONLINE, client_address, sock, exit_loop);
    } else {
        auto* addr = new sockaddr_in(client_address);
        users[username] = addr;
        
        auto msg = chat::jack_msg();
        sock.sendto(reinterpret_cast<const char*>(&msg), sizeof(msg), 0, (sockaddr*)&client_address, sizeof(client_address));
        
        for (const auto& user : users) {
            if (user.first != username) {
                auto broadcastMsg = chat::broadcast_msg("Server", username + " has joined the chat.");
                sock.sendto(reinterpret_cast<const char*>(&broadcastMsg), sizeof(broadcastMsg), 0, (sockaddr*)user.second, sizeof(sockaddr_in));
            }
        }

        handle_list(users, USER_ALL, "", client_address, sock, exit_loop);
    }
}
```
- `handle_directmessage`: Enable direct messaging between clients.
```cpp
void handle_directmessage(
     online_users& users, std::string sender_username, std::string message,
    struct sockaddr_in& sender_address, uwe::socket& sock, bool& exit_loop) {
    
    auto separator_pos = message.find(':');
    if (separator_pos != std::string::npos) {
        std::string recipient_username = message.substr(0, separator_pos);
        std::string actual_message = message.substr(separator_pos + 1);

        auto it = users.find(recipient_username);
        if (it != users.end()) {
            // Construct the direct message
            auto dm_msg = chat::dm_msg(sender_username, actual_message);
            
            // Send the direct message to the intended recipient
            sock.sendto(reinterpret_cast<const char*>(&dm_msg), sizeof(dm_msg), 0,
                        (sockaddr*)it->second, sizeof(sockaddr_in));
            DEBUG("Direct message sent from %s to %s: %s\n", sender_username.c_str(), recipient_username.c_str(), actual_message.c_str());
        } else {
            // Recipient user not found, handle error
            // handle_error(ERR_USER_NOT_FOUND, sender_address, sock, exit_loop);
        }
    } else {
        // Malformed direct message, handle error
        // handle_error(ERR_INVALID_MESSAGE, sender_address, sock, exit_loop);
    }
}
```
- `handle_exit`: Handle requests to shut down the server.
```cpp
void handle_exit(
    online_users& users, std::string, std::string, 
    struct sockaddr_in& client_address, uwe::socket& sock, bool& exit_loop) {
    
    for (const auto& user : users) {
        auto msg = chat::exit_msg();
        sock.sendto(reinterpret_cast<const char*>(&msg), sizeof(msg), 0, (sockaddr*)user.second, sizeof(sockaddr_in));
    }
    users.clear();
    exit_loop = true;
}
```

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
```cpp
 case chat::DIRECTMESSAGE: {
                                if (cmds.size() >= 3) {
                                    std::string recipient_username = cmds[1];
                                    std::string actual_message = cmds[2];
                                    for (size_t i = 3; i < cmds.size(); ++i) {
                                        actual_message += ":" + cmds[i];
                                    }
                                    chat::chat_message dm_msg = chat::dm_msg(username, recipient_username + ":" + actual_message);
                                    sock.sendto(reinterpret_cast<const char*>(&dm_msg), sizeof(dm_msg), 0,
                                                (sockaddr*)&server_address, sizeof(server_address));
                                }
                                break;
                            }
```
![Project Diagram](./iot_ws2_part2/fs.png "Project Diagram")

- **List, Leave, and Exit Commands:** Implement additional commands allowing users to list all users, leave the chat, or exit the application.
```cpp
// If the LEAVE command was received, mark as having sent the leave command and send a leave message to the server.
                            case chat::LEAVE: {
                                DEBUG("Received LEAVE from GUI\n");
                                sent_leave = true;
                                chat::chat_message leave_msg = chat::leave_msg();
                                sock.sendto(reinterpret_cast<const char*>(&leave_msg), sizeof(chat::chat_message), 0, (sockaddr*)&server_address, sizeof(server_address));      
                                break;
                            }
                            // If the EXIT command was received, send an exit message to the server and set the loop flag to exit.
                            case chat::EXIT: {
                                DEBUG("Received Exit from GUI\n");
                                chat::chat_message exit_msg = chat::exit_msg();
                                sock.sendto(reinterpret_cast<const char*>(&exit_msg), sizeof(chat::chat_message), 0,
                                            (sockaddr*)&server_address, sizeof(server_address));
                                exit_loop = true;  
                                break;
                            }
```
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
