
#ifndef HAND_H
#define HAND_H

#include <iostream>
#include <array>
#include <vector>
#include <string>
#include <utility>

using namespace std;

// ==========================================
// 1. LANDMARK STRUCTURE
// ==========================================

struct Landmark {
    double x;
    double y;
    double z;

    Landmark(double x = 0.0,
             double y = 0.0,
             double z = 0.0)
        : x(x), y(y), z(z) {}
};


// ==========================================
// 2. HAND CLASS
// ==========================================

class Hand {

private:

    string handSide;

    // Array: stores exactly 21 landmarks
    array<Landmark, 21> landmarks;

    // Vector: stores landmark connections
    vector<pair<int, int>> connections;

    // Graph: adjacency list representation
    vector<vector<int>> graph;

public:

    // ======================================
    // CONSTRUCTOR
    // ======================================

    Hand(string side = "Unknown")
        : handSide(side), graph(21) {

        initializeConnections();
    }


    // ======================================
    // SET LANDMARK
    // ======================================

    void setLandmark(int index, double x,
                     double y, double z) {

        if (index < 0 || index >= 21)
            return;

        landmarks[index] = Landmark(x, y, z);
    }


    // ======================================
    // GET LANDMARK
    // ======================================

    Landmark getLandmark(int index) const {

        if (index < 0 || index >= 21)
            return Landmark();

        return landmarks[index];
    }


    // ======================================
    // GET HAND SIDE
    // ======================================

    string getHandSide() const {
        return handSide;
    }


    // ======================================
    // GRAPH CONNECTIONS
    // ======================================

    void initializeConnections() {

        connections = {

            // Thumb
            {0, 1}, {1, 2}, {2, 3}, {3, 4},

            // Index finger
            {0, 5}, {5, 6}, {6, 7}, {7, 8},

            // Middle finger
            {0, 9}, {9, 10}, {10, 11}, {11, 12},

            // Ring finger
            {0, 13}, {13, 14}, {14, 15}, {15, 16},

            // Little finger
            {0, 17}, {17, 18}, {18, 19}, {19, 20},

            // Palm connections
            {5, 9}, {9, 13}, {13, 17}
        };

        for (const auto& edge : connections) {

            int first = edge.first;
            int second = edge.second;

            graph[first].push_back(second);
            graph[second].push_back(first);
        }
    }


    // ======================================
    // DISPLAY GRAPH INFORMATION
    // ======================================

    void displayGraph() const {

        cout << "\nHand Landmark Graph\n";

        for (int i = 0; i < 21; i++) {

            cout << "Landmark " << i << " -> ";

            for (int neighbor : graph[i]) {
                cout << neighbor << " ";
            }

            cout << endl;
        }
    }


    // ======================================
    // DISPLAY LANDMARKS
    // ======================================

    void displayLandmarks() const {

        cout << "\nHand Side: " << handSide << endl;

        for (int i = 0; i < 21; i++) {

            cout << "Landmark " << i << ": "
                 << landmarks[i].x << ", "
                 << landmarks[i].y << ", "
                 << landmarks[i].z << endl;
        }
    }


    // ======================================
    // GET GRAPH CONNECTIONS
    // ======================================

    const vector<vector<int>>& getGraph() const {
        return graph;
    }


    // ======================================
    // GET ALL LANDMARKS
    // ======================================

    const array<Landmark, 21>& getLandmarks() const {
        return landmarks;
    }
};

#endif
