// OWNER: Jana Hassan
// RB structure + insert (Node, NIL, less, insert, insertFixup, rotations)
#pragma once

// ======================= RED-BLACK TREE =======================
// ---------------------------------------------------------------
// OWNER: Jana Hassan (structure + insert)
// Be ready to explain: the 3 RB rules, why new nodes are red,
// the NIL sentinel, and the ordering in less()
// ---------------------------------------------------------------
struct Node {
    Process* p;
    Node *l, *r, *par;
    bool red;
};

class RBTree {
public:
    Node* NIL;       // sentinel (always black)
    Node* root;
    Node* leftmost;  // cached minimum -> O(1) getMin
    int sz = 0;

    RBTree() {
        NIL = new Node{nullptr, nullptr, nullptr, nullptr, false};
        NIL->l = NIL->r = NIL->par = NIL;
        root = leftmost = NIL;
    }
    ~RBTree() { destroy(root); delete NIL; }

    // order by vruntime, tie-break by pid
    static bool less(const Process* a, const Process* b) {
        if (a->vruntime != b->vruntime) return a->vruntime < b->vruntime;
        return a->pid < b->pid;
    }

    bool empty() const { return sz == 0; }
    Process* getMin() const { return leftmost == NIL ? nullptr : leftmost->p; }

    // OWNER: Jana Hassan
    Node* insert(Process* p) {
        Node* z = new Node{p, NIL, NIL, NIL, true};
        Node *y = NIL, *x = root;
        while (x != NIL) {
            y = x;
            x = less(p, x->p) ? x->l : x->r;
        }
        z->par = y;
        if (y == NIL) root = z;
        else if (less(p, y->p)) y->l = z;
        else y->r = z;
        if (leftmost == NIL || less(p, leftmost->p)) leftmost = z;
        insertFixup(z);
        sz++;
        return z;
    }

    // OWNER: Kareem Youssef (delete + extract min)
    Process* extractMin();
    void remove(Node* z);

    // OWNER: Jana Khaled (testing + visuals)
    void print() const;
    bool valid() const;

    // GUI ADDITION: export the tree shape for drawing (in-order x, depth y)
    void snapshot(vector<VizNode>& out) const;

private:
    void snapRec(Node* n, int depth, int parent, vector<VizNode>& out, int& counter) const;
    void destroy(Node* n) {
        if (n == NIL) return;
        destroy(n->l);
        destroy(n->r);
        delete n;
    }
    // OWNER: Kareem Youssef
    Node* minimum(Node* x) const;
    // OWNER: Jana Hassan (rotations)
    void rotateLeft(Node* x) {
        Node* y = x->r;
        x->r = y->l;
        if (y->l != NIL) y->l->par = x;
        y->par = x->par;
        if (x->par == NIL) root = y;
        else if (x == x->par->l) x->par->l = y;
        else x->par->r = y;
        y->l = x;
        x->par = y;
    }
    void rotateRight(Node* x) {
        Node* y = x->l;
        x->l = y->r;
        if (y->r != NIL) y->r->par = x;
        y->par = x->par;
        if (x->par == NIL) root = y;
        else if (x == x->par->r) x->par->r = y;
        else x->par->l = y;
        y->r = x;
        x->par = y;
    }
    // OWNER: Kareem Youssef
    void transplant(Node* u, Node* v);
    // OWNER: Jana Hassan (the 3 insert cases, by uncle's color)
    void insertFixup(Node* z) {
        while (z->par->red) {
            if (z->par == z->par->par->l) {
                Node* y = z->par->par->r;  // uncle
                if (y->red) {
                    z->par->red = false;
                    y->red = false;
                    z->par->par->red = true;
                    z = z->par->par;
                } else {
                    if (z == z->par->r) { z = z->par; rotateLeft(z); }
                    z->par->red = false;
                    z->par->par->red = true;
                    rotateRight(z->par->par);
                }
            } else {
                Node* y = z->par->par->l;
                if (y->red) {
                    z->par->red = false;
                    y->red = false;
                    z->par->par->red = true;
                    z = z->par->par;
                } else {
                    if (z == z->par->l) { z = z->par; rotateRight(z); }
                    z->par->red = false;
                    z->par->par->red = true;
                    rotateLeft(z->par->par);
                }
            }
        }
        root->red = false;
    }
    // OWNER: Kareem Youssef (the 4 fixup cases)
    void deleteFixup(Node* x);
    // OWNER: Jana Khaled
    int check(Node* n, bool& ok) const;
    void printRec(Node* n, int depth) const;
};
