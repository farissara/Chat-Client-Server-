#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <cstdlib>

#include <atomic>
#include <iostream>

// IOT socket api
#include <iot/socket.hpp>

#include <chat.hpp>
#include <gui.hpp>
#include <colors.hpp>
#include <util.hpp>

namespace {
std::atomic<bool> sent_leave{false};
};

//---------------------------------------------------------------------------------------

/**
 * @brief Convert a string command from the UI into a chat command.
 *  NOTE: It is only a subset of all command types.
 * 
 * @param cmd command to convert
 * @return command type ID representing the passed in command
*/
chat::chat_type to_type(std::string cmd) {
  switch(string_to_int(cmd.c_str())) {
    // case string_to_int("join"): return chat::JOIN;
    // case string_to_int("bc"): return chat::BROADCAST;
    case string_to_int("dm"): return chat::DIRECTMESSAGE;
    case string_to_int("list"): return chat::LIST;
    case string_to_int("leave"): return chat::LEAVE;
    case string_to_int("exit"): return chat::EXIT;
    default:
      return chat::UNKNOWN; 
  }

  return chat::UNKNOWN; // unknowntype
}

//----------------------------------------------------------------------------------------

std::pair<std::thread, Channel<chat::chat_message>> make_receiver(uwe::socket* sock) {
    auto [tx, rx] = make_channel<chat::chat_message>();
  
    std::thread receiver_thread([tx = std::move(tx), sock]() mutable {
        try {
            for (;;) {
                chat::chat_message msg;
                sockaddr_in sender_address;
                size_t sender_address_len = sizeof(sender_address);

                // receive message from server
                int len = sock->recvfrom(
                    &msg, // Direct reference to msg as void*
                    sizeof(msg), // length of message
                    0, // flags, only 0 supported
                    (sockaddr*)&sender_address, // source address
                    &sender_address_len // length of source address, adjusted to size_t*
                );

                if (len == sizeof(chat::chat_message)) {
                    // Message received successfully, send it over channel (tx) to main UI thread
                    tx.send(msg);

                    // exit receiver thread if necessary
                    if (msg.type_ == chat::EXIT || (msg.type_ == chat::LACK && sent_leave.load())) {
                        break;
                    }
                } else {
                    // Handle error or unexpected packet size
                    DEBUG("Error receiving packet or unexpected packet size\n");
                }
            }
        }
        catch(...) {
            DEBUG("Caught exception in receiver thread\n");
        }
    }); // Note the change here: removed incorrect argument

    return {std::move(receiver_thread), std::move(rx)};
}

int main(int argc, char ** argv) {
    if (argc != 4) {
        printf("USAGE: %s <ipaddress> <port> <username>\n", argv[0]);
        exit(0);
    }

    std::string username{argv[3]};
    // Set client IP address
    uwe::set_ipaddr(argv[1]);

    const char* server_name = "192.168.1.74";
	
	const int server_port = SERVER_PORT;

    sockaddr_in server_address;
	memset(&server_address, 0, sizeof(server_address));
	server_address.sin_family = AF_INET;

	// creates binary representation of server name and stores it as sin_addr
	inet_pton(AF_INET, server_name, &server_address.sin_addr);

	// htons: port in network order format
	server_address.sin_port = htons(server_port);

	// open socket
	uwe::socket sock{AF_INET, SOCK_DGRAM, 0};

	// port for client
	const int client_port = std::atoi(argv[2]);

	// socket address used for the client
	struct sockaddr_in client_address;
	memset(&client_address, 0, sizeof(client_address));
	client_address.sin_family = AF_INET;
	client_address.sin_port = htons(client_port);
	inet_pton(AF_INET, uwe::get_ipaddr().c_str(), &client_address.sin_addr);

	sock.bind((struct sockaddr *)&client_address, sizeof(client_address));

    chat::chat_message msg = chat::join_msg(username);

    // send data
	int len = sock.sendto(
        reinterpret_cast<const char*>(&msg), sizeof(chat::chat_message), 0,
	    (sockaddr*)&server_address, sizeof(server_address));
        
    DEBUG("Join message (%s) sent, waiting for JACK\n", username.c_str());
    // wait for JACK
    sock.recvfrom(reinterpret_cast<char*>(&msg), sizeof(chat::chat_message), 0, nullptr, nullptr);

    if (msg.type_ == chat::JACK) {
        DEBUG("Received jack\n");

        // create GUI thread and communication channels
        auto [gui_thread, gui_tx, gui_rx] = chat::make_gui();
        auto [rec_thread, rec_rx] = make_receiver(&sock);

        // going to need recv thread for messages from server
        // Establish a loop flag to control the exit from the main event loop.
        bool exit_loop = false;
        // Start the main event loop. Continue as long as `exit_loop` is false.
        for(;!exit_loop;) {
            // Check if there are any messages from the GUI to handle, and ensure we haven't sent a leave command already.
            if (!gui_rx.empty() && !sent_leave) {
                // Attempt to receive a message from the GUI.
                auto result = gui_rx.recv();
                // If a message was received from the GUI...
                if (result) {
                    // Split the received GUI message on ':' to separate commands and parameters.
                    auto cmds = split(*result, ':');
                    // If the command requires parameters...
                    if (cmds.size() > 1) {
                        // Convert the command string into a chat command type.
                        chat::chat_type type = to_type(cmds[0]);
                        // Handle the received command appropriately.
                        switch(type) {
                            // If the EXIT command was received, send an exit message to the server and set the loop flag to exit.
                            case chat::EXIT: {
                                DEBUG("Received Exit from GUI\n");
                                chat::chat_message exit_msg = chat::exit_msg();
                                sock.sendto(reinterpret_cast<const char*>(&exit_msg), sizeof(chat::chat_message), 0,
                                            (sockaddr*)&server_address, sizeof(server_address));
                                exit_loop = true;  
                                break;
                            }
                            // If the LEAVE command was received, mark as having sent the leave command and send a leave message to the server.
                            case chat::LEAVE: {
                                DEBUG("Received LEAVE from GUI\n");
                                sent_leave = true;
                                chat::chat_message leave_msg = chat::leave_msg();
                                sock.sendto(reinterpret_cast<const char*>(&leave_msg), sizeof(chat::chat_message), 0, (sockaddr*)&server_address, sizeof(server_address));      
                                break;
                            }
                            // The LIST command requires specific handling not shown here.
                            case chat::LIST: {
                                DEBUG("Received LIST from GUI\n");
                                break;
                            }
                            // If the DIRECTMESSAGE command was received, construct and send a direct message to the specified user.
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
                            // Default case for handling unimplemented or unknown commands.
                            default: {
                                if (cmds.size() == 2) {
                                    DEBUG("Received message from GUI\n");
                                }
                                break;
                            }
                        } 
                    } else {
                        // Handle broadcasting a message to all online users.
                        chat::chat_message msg = chat::broadcast_msg(username, *result);
                        sock.sendto(reinterpret_cast<const char*>(&msg), sizeof(chat::chat_message), 0,
                                    (sockaddr*)&server_address, sizeof(server_address));
                    }
                }
            }
            // Check if there are any messages from the server to be processed and ensure the loop hasn't been marked for exit.
            if (!rec_rx.empty() && !exit_loop) {
                // Receive a message from the server, if available.
                auto result = rec_rx.recv();
                // If a message was successfully received...
                if (result) {
                    // Determine the type of message received and act accordingly.
                    switch ((*result).type_) {
                        // If a LEAVE message is received, remove the specified user from the GUI.
                        case chat::LEAVE: {
                            chat::display_command cmd{chat::GUI_USER_REMOVE};
                            cmd.text_ = std::string{(char*)(*result).username_}; // Convert the username part of the message to a string.
                            gui_tx.send(cmd); // Send the command to the GUI for processing.
                            break;
                        }
                        // If an EXIT message is received, indicate that it's time to exit the loop.
                        case chat::EXIT: {
                            DEBUG("Received EXIT\n"); // Log the event for debugging purposes.
                            exit_loop = true; // Set the flag to break out of the main loop.
                            break;
                        }
                        // If a LACK (leave acknowledgment) message is received after sending a leave command, also prepare to exit.
                        case chat::LACK: {
                            DEBUG("Received LACK\n"); // Log the event.
                            if (sent_leave) { // If a leave command has previously been sent...
                                exit_loop = true; // ...set the flag to exit the loop.
                                break;
                            }
                        }
                        // If a BROADCAST message is received, display it on the GUI console.
                        case chat::BROADCAST: {
                            std::string msg{(char*)(*result).username_}; // Extract the username.
                            msg.append(": "); // Format the message with a colon and space.
                            msg.append((char*)(*result).message_); // Append the actual message.
                            chat::display_command cmd{chat::GUI_CONSOLE, msg}; // Create a command to display the message.
                            gui_tx.send(cmd); // Send it to the GUI for display.
                            break;
                        }
                        // If a DIRECTMESSAGE is received, format it for display and send it to the GUI console.
                        case chat::DIRECTMESSAGE: {
                            std::string msg{"dm("}; // Start formatting the direct message.
                            msg.append((char*)(*result).username_); // Add the sender's username.
                            msg.append("): "); // Close the username section and append the message.
                            msg.append((char*)(*result).message_); // Add the actual message content.
                            chat::display_command cmd{chat::GUI_CONSOLE, msg}; // Create a command to display the message.
                            gui_tx.send(cmd); // Send the command to the GUI for display.
                            break;
                        }
                        // If a LIST message is received, update the user list in the GUI.
                        case chat::LIST: {
                            bool end = false; // Flag to indicate the end of the user list.
                            // Split the username field on ':' to parse the list of usernames.
                            auto users = split(std::string{(char*)(*result).username_}, ':');
                            // Iterate over the list of usernames.
                            for (auto u: users) {
                                if (u.compare("END") == 0) { // If the "END" marker is found...
                                    end = true; // ...set the flag indicating the end of the list.
                                    break; // Exit the loop.
                                }
                                chat::display_command cmd{chat::GUI_USER_ADD, u}; // Create a command to add each user to the GUI list.
                                gui_tx.send(cmd); // Send the command to the GUI for processing.
                            }

                            // Handle additional users if the "END" marker was not in the first part of the message.
                            if (!end) {
                                auto users = split(std::string{(char*)(*result).message_}, ':');
                                for (auto u: users) {
                                    if (u.compare("END") == 0) {
                                        break; // Exit the loop once the "END" marker is found.
                                    }
                                }
                            }

                            break;
                        }
                        // If an ERROR message is received, you may want to handle it or log it. Implementation is omitted here.
                        case chat::ERROR: {
                            break;
                        }
                        // Handle any other message types that are not explicitly covered above.
                        default: {
                            // Implementation for handling other types of messages can be added here.
                            break;
                        }
                    }
                }
            }
    
        }
// Continuation of the main loop or other processing


        DEBUG("Exited loop\n");
        // send message to GUI to exit
        chat::display_command cmd{chat::GUI_EXIT};
        gui_tx.send(cmd);
        gui_thread.join();
        rec_thread.join();
        
        // so done...
        DEBUG("Time to rest\n");
    }
    else {
        DEBUG("Received invalid jack\n");
    }

    return 0;
}
