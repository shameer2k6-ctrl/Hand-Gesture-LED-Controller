
#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <cmath>

#include <winsock2.h>
#include <ws2tcpip.h>

#include "../include/Hand.h"
#include "../include/GestureRecognizer.h"

#pragma comment(lib, "ws2_32.lib")

using namespace std;

class LandmarkServer {

private:

    SOCKET serverSocket;
    SOCKET clientSocket;

    const int PORT = 5000;

    GestureRecognizer recognizer;

    string lastLeftGesture;
    string lastRightGesture;


    // Send a complete response to Python.
    bool sendResponse(const string& response) {

        string data = response + "\n";

        int totalSent = 0;
        int dataLength = static_cast<int>(data.size());

        while (totalSent < dataLength) {

            int sent = send(
                clientSocket,
                data.c_str() + totalSent,
                dataLength - totalSent,
                0
            );

            if (sent == SOCKET_ERROR || sent == 0) {
                return false;
            }

            totalSent += sent;
        }

        return true;
    }


public:

    LandmarkServer() {
        serverSocket = INVALID_SOCKET;
        clientSocket = INVALID_SOCKET;
    }


    // Start the TCP server.
    bool start() {

        WSADATA wsaData;

        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            cout << "Winsock initialization failed.\n";
            return false;
        }

        serverSocket = socket(
            AF_INET,
            SOCK_STREAM,
            IPPROTO_TCP
        );

        if (serverSocket == INVALID_SOCKET) {
            cout << "Socket creation failed.\n";
            return false;
        }

        sockaddr_in serverAddress{};

        serverAddress.sin_family = AF_INET;
        serverAddress.sin_port = htons(PORT);
        serverAddress.sin_addr.s_addr =
            inet_addr("127.0.0.1");

        if (bind(
            serverSocket,
            (sockaddr*)&serverAddress,
            sizeof(serverAddress)
        ) == SOCKET_ERROR) {

            cout << "Bind failed. Is port 5000 already in use?\n";
            return false;
        }

        if (listen(serverSocket, 1) == SOCKET_ERROR) {
            cout << "Listening failed.\n";
            return false;
        }

        cout << "C++ Landmark Server started.\n";
        cout << "Waiting for Python connection on port "
             << PORT << "...\n";

        return true;
    }


    // Receive landmark data from Python.
    void receiveData() {

        char buffer[4096];
        string pendingData;

        while (true) {

            clientSocket = accept(
                serverSocket,
                nullptr,
                nullptr
            );

            if (clientSocket == INVALID_SOCKET) {
                cout << "Client connection failed.\n";
                continue;
            }

            cout << "\nPython connected successfully!\n";

            while (true) {

                int bytesReceived = recv(
                    clientSocket,
                    buffer,
                    sizeof(buffer),
                    0
                );

                if (bytesReceived <= 0) {
                    cout << "\nPython disconnected.\n";
                    break;
                }

                pendingData.append(buffer, bytesReceived);

                size_t newlinePosition;

                while (
                    (newlinePosition = pendingData.find('\n'))
                    != string::npos
                ) {

                    string message =
                        pendingData.substr(0, newlinePosition);

                    pendingData.erase(
                        0,
                        newlinePosition + 1
                    );

                    processMessage(message);
                }
            }

            closesocket(clientSocket);
            clientSocket = INVALID_SOCKET;

            lastLeftGesture.clear();
            lastRightGesture.clear();
        }
    }


    // Process one hand message.
    void processMessage(const string& message) {

        stringstream stream(message);

        string messageType;
        string handSide;
        int landmarkCount;

        getline(stream, messageType, ',');
        getline(stream, handSide, ',');

        if (!(stream >> landmarkCount)) {
            return;
        }

        if (
            messageType != "HAND" ||
            landmarkCount != 21 ||
            (handSide != "Left" && handSide != "Right")
        ) {
            return;
        }


        // Read all 63 landmark coordinates.
        vector<double> coordinates;
        char comma;

        for (int i = 0; i < landmarkCount * 3; i++) {

            if (!(stream >> comma >> ws) || comma != ',') {
                return;
            }

            double value;

            if (!(stream >> value) || !isfinite(value)) {
                return;
            }

            coordinates.push_back(value);
        }

        if (coordinates.size() != 63) {
            return;
        }


        // Reject completely empty landmark data.
        bool hasValidData = false;

        for (double value : coordinates) {

            if (value != 0.0) {
                hasValidData = true;
                break;
            }
        }

        if (!hasValidData) {
            return;
        }


        // Create the Hand object.
        Hand currentHand(handSide);

        for (int i = 0; i < 21; i++) {

            double x = coordinates[i * 3];
            double y = coordinates[i * 3 + 1];
            double z = coordinates[i * 3 + 2];

            currentHand.setLandmark(i, x, y, z);
        }


        // =====================================
        // INDIVIDUAL FINGER RECOGNITION
        // =====================================

        FingerStates fingers =
            recognizer.detectFingers(currentHand);


        // =====================================
        // OVERALL GESTURE RECOGNITION
        // =====================================

        string detectedGesture =
            recognizer.recognize(currentHand);


        // =====================================
        // SEND RESULTS TO PYTHON
        // =====================================

        // Format:
        // RESULT,Right,OPEN PALM,OPEN,OPEN,OPEN,OPEN,OPEN

        string response =
            "RESULT," + handSide + "," + detectedGesture;

        for (const string& state : fingers.states) {

            response += "," + state;
        }

        if (!sendResponse(response)) {

            cout << "Failed to send result to Python.\n";
            return;
        }


        // =====================================
        // PRINT GESTURE WHEN IT CHANGES
        // =====================================

        string& previousGesture =
            (handSide == "Left")
            ? lastLeftGesture
            : lastRightGesture;

        if (detectedGesture != previousGesture) {

            cout << "\n------------------------------\n";

            cout << handSide << " Hand: "
                 << detectedGesture << "\n";

            cout << "Thumb:  " << fingers.states[0] << "\n";
            cout << "Index:  " << fingers.states[1] << "\n";
            cout << "Middle: " << fingers.states[2] << "\n";
            cout << "Ring:   " << fingers.states[3] << "\n";
            cout << "Pinky:  " << fingers.states[4] << "\n";

            cout << "------------------------------\n";

            previousGesture = detectedGesture;
        }
    }


    // Destructor.
    ~LandmarkServer() {

        if (clientSocket != INVALID_SOCKET) {
            closesocket(clientSocket);
        }

        if (serverSocket != INVALID_SOCKET) {
            closesocket(serverSocket);
        }

        WSACleanup();
    }

};


// =====================================
// MAIN FUNCTION
// =====================================

int main() {

    LandmarkServer server;

    if (!server.start()) {
        return 1;
    }

    server.receiveData();

    return 0;
}
