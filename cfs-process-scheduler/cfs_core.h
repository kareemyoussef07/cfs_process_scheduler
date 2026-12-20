// CFS-style Process Scheduler using a Red-Black Tree
// Build:  g++ -std=c++17 -O2 cfs_scheduler.cpp -o cfs
// Run:    ./cfs                (built-in demo workload)
//         ./cfs workload.txt   (lines: name arrival burst nice)
//         ./cfs --test         (stress test the RB tree)
//
// OWNERS
//   Karim Wael    : CFS scheduler (Process, PRIO_TO_WEIGHT, runCFS)
//   Jana Hassan   : RB structure + insert (Node, NIL, less, insert, insertFixup, rotations)
//   Kareem Youssef: RB delete (remove, deleteFixup, transplant, minimum, extractMin, leftmost)
//   Menna Khaled  : Baseline + metrics (runRR, computeMetrics, printProcTable, printMetrics, main input)
//   Jana Khaled   : Testing + visuals (valid, check, selfTest, print, printRec) + demo
// ---------------------------------------------------------------
// GUI VERSION: the scheduler / RB-tree code below is the team's
// original. The only additions are marked "GUI ADDITION" (trace
// recording so the window can draw the Gantt chart and the tree).
// main() was removed because the Qt app has its own main().
// Logic is split into 5 owner files. This header only joins them
// so the Qt GUI can keep including cfs_core.h.
// ---------------------------------------------------------------
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <algorithm>
#include <deque>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif
using namespace std;

#include "Karim_Wael.h"

// ---------------- GUI ADDITION: trace structures ----------------
struct VizNode {            // one tree node, ready to draw
    string name;
    double vr;
    bool red;
    int depth;
    int x;                  // in-order index (left to right)
    int parent;             // index in the vector, -1 for root
    bool isMin;             // the cached leftmost
};
struct Seg { string name; int pid; int start, end; };   // Gantt segment
struct Step {                                           // one tree snapshot
    int time;
    string text;
    string running;
    double minVr;
    vector<VizNode> nodes;
};
struct Trace {
    vector<Seg> gantt;
    vector<Step> steps;
};

#include "Jana_Hassan.h"
#include "Kareem_Youssef.h"
#include "Jana_Khaled.h"
#include "Menna_Khaled.h"

// ---------------- GUI ADDITION: trace helpers ----------------
inline string f1(double v) { ostringstream o; o << fixed << setprecision(1) << v; return o.str(); }
inline void snap(Trace* tr, int time, const string& text, const RBTree& t, const string& running, double minVr) {
    Step s;
    s.time = time; s.text = text; s.running = running; s.minVr = minVr;
    t.snapshot(s.nodes);
    tr->steps.push_back(std::move(s));
}

#define KARIM_WAEL_INCLUDE_SCHEDULER
#include "Karim_Wael.h"

// GUI ADDITION: export the tree shape for drawing (in-order x, depth y)
inline void RBTree::snapshot(vector<VizNode>& out) const {
    int counter = 0;
    snapRec(root, 0, -1, out, counter);
}

inline void RBTree::snapRec(Node* n, int depth, int parent, vector<VizNode>& out, int& counter) const {
    if (n == NIL) return;
    int idx = (int)out.size();
    out.push_back({n->p->name, n->p->vruntime, n->red, depth, 0, parent, n == leftmost});
    snapRec(n->l, depth + 1, idx, out, counter);
    out[idx].x = counter++;
    snapRec(n->r, depth + 1, idx, out, counter);
}
