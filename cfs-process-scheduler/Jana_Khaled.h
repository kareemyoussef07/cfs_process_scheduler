// OWNER: Jana Khaled
// Testing + visuals (valid, check, selfTest, print, printRec) + demo
#pragma once

// ---------------------------------------------------------------
// OWNER: Jana Khaled (testing + visuals)
// Be ready to explain: how to read the sideways tree, and what
// valid() checks (see check() below)
// ---------------------------------------------------------------
// visualize sideways: right subtree on top, root at left
inline void RBTree::print() const {
    if (root == NIL) { cout << "  (empty tree)\n"; return; }
    printRec(root, 0);
}

// checks all RB properties + BST order + cached leftmost
inline bool RBTree::valid() const {
    bool ok = !root->red;
    check(root, ok);
    if (root != NIL && leftmost != minimum(root)) ok = false;
    if (root == NIL && leftmost != NIL) ok = false;
    return ok;
}

// OWNER: Jana Khaled (returns black height; flags any violated property)
inline int RBTree::check(Node* n, bool& ok) const {
    if (n == NIL) return 1;
    if (n->red && (n->l->red || n->r->red)) ok = false;
    if (n->l != NIL && (less(n->p, n->l->p) || n->l->par != n)) ok = false;
    if (n->r != NIL && (less(n->r->p, n->p) || n->r->par != n)) ok = false;
    int a = check(n->l, ok), b = check(n->r, ok);
    if (a != b) ok = false;
    return a + (n->red ? 0 : 1);
}

// OWNER: Jana Khaled
inline void RBTree::printRec(Node* n, int depth) const {
    if (n == NIL) return;
    printRec(n->r, depth + 1);
    cout << string(depth * 6, ' ') << (n->red ? "R" : "B") << "(" << n->p->name
         << " vr=" << fixed << setprecision(1) << n->p->vruntime << ")\n";
    printRec(n->l, depth + 1);
}

// ======================= STRESS TEST =======================
// ---------------------------------------------------------------
// OWNER: Jana Khaled (testing)
// Be ready to explain: why vruntime = rng() % 500 (many ties on
// purpose), and what each FAIL message means
// ---------------------------------------------------------------
inline void selfTest() {
    mt19937 rng(42);
    for (int round = 0; round < 20; round++) {
        RBTree t;
        vector<Process> procs(1500);
        vector<Node*> handles;
        for (int i = 0; i < (int)procs.size(); i++) {
            procs[i].pid = i;
            procs[i].name = "P" + to_string(i);
            procs[i].vruntime = (rng() % 500);  // many ties on purpose
            handles.push_back(t.insert(&procs[i]));
            if (!t.valid()) { cout << "FAIL after insert " << i << "\n"; return; }
        }
        // delete half at random by handle
        shuffle(handles.begin(), handles.end(), rng);
        for (int i = 0; i < 750; i++) {
            t.remove(handles[i]);
            if (!t.valid()) { cout << "FAIL after remove " << i << "\n"; return; }
        }
        // drain with extractMin: must come out sorted
        Process* prev = nullptr;
        while (!t.empty()) {
            Process* p = t.extractMin();
            if (prev && RBTree::less(p, prev)) { cout << "FAIL: extractMin order\n"; return; }
            prev = p;
            if (!t.valid()) { cout << "FAIL during drain\n"; return; }
        }
    }
    cout << "RB tree self-test PASSED (20 rounds x 1500 inserts, 750 random deletes, full drain)\n";
}
