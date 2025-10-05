# CMake Server-Client Project

This project implements a simple server-client architecture using CMake. The project consists of two main components: a client and a server.

## Project Structure

- **client/**: Contains the client application.
  - **include/**: Header files for the client.
  - **src/**: Source files for the client.
  
- **server/**: Contains the server application.
  - **include/**: Header files for the server.
  - **src/**: Source files for the server.

## Building the Project

To build the project, follow these steps:

1. Navigate to the project directory:
   ```bash
   cd cmake-server-client
   ```

2. Create a build directory:
   ```bash
   mkdir build
   cd build
   ```

3. Run CMake to configure the project:
   ```bash
   cmake ..
   ```

4. Build the project:
   ```bash
   make
   ```

## Running the Applications

After building the project, you can run the server and client applications. Make sure to start the server before running the client.

1. Start the server:
   ```bash
   ./server/server
   ```

2. In a separate terminal, run the client:
   ```bash
   ./client/client
   ```

## License

This project is licensed under the MIT License. See the LICENSE file for more details.