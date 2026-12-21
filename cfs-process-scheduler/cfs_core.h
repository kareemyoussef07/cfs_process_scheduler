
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

struct VizNode {           
    string name;
    double vr;
    bool red;
    int depth;
    int x;                  
    int parent;            
    bool isMin;           
};
struct Seg { string name; int pid; int start, end; };  
struct Step {                                          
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


inline string f1(double v) { ostringstream o; o << fixed << setprecision(1) << v; return o.str(); }
inline void snap(Trace* tr, int time, const string& text, const RBTree& t, const string& running, double minVr) {
    Step s;
    s.time = time; s.text = text; s.running = running; s.minVr = minVr;
    t.snapshot(s.nodes);
    tr->steps.push_back(std::move(s));
}

#define KARIM_WAEL_INCLUDE_SCHEDULER
#include "Karim_Wael.h"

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
