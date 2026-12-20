// OWNER: Kareem Youssef
// RB delete (remove, deleteFixup, transplant, minimum, extractMin, leftmost)
#pragma once

// ---------------------------------------------------------------
// OWNER: Kareem Youssef (delete + extract min)
// Be ready to explain: the 3 delete cases, the successor idea,
// why fixup runs only when a black node is removed, 4 fixup cases
// ---------------------------------------------------------------
// removes the leftmost node and returns its process
inline Process* RBTree::extractMin() {
    if (leftmost == NIL) return nullptr;
    Process* p = leftmost->p;
    remove(leftmost);
    return p;
}

inline void RBTree::remove(Node* z) {
    // update cached leftmost BEFORE structure changes
    if (z == leftmost) leftmost = (z->r != NIL) ? minimum(z->r) : z->par;
    Node *y = z, *x;
    bool yOrigRed = y->red;
    if (z->l == NIL) {
        x = z->r;
        transplant(z, z->r);
    } else if (z->r == NIL) {
        x = z->l;
        transplant(z, z->l);
    } else {
        y = minimum(z->r);
        yOrigRed = y->red;
        x = y->r;
        if (y->par == z) x->par = y;
        else {
            transplant(y, y->r);
            y->r = z->r;
            y->r->par = y;
        }
        transplant(z, y);
        y->l = z->l;
        y->l->par = y;
        y->red = z->red;
    }
    if (!yOrigRed) deleteFixup(x);
    delete z;
    sz--;
}

// OWNER: Kareem Youssef
inline Node* RBTree::minimum(Node* x) const {
    while (x->l != NIL) x = x->l;
    return x;
}

// OWNER: Kareem Youssef
inline void RBTree::transplant(Node* u, Node* v) {
    if (u->par == NIL) root = v;
    else if (u == u->par->l) u->par->l = v;
    else u->par->r = v;
    v->par = u->par;  // intentionally also for v == NIL
}

// OWNER: Kareem Youssef (the 4 fixup cases)
inline void RBTree::deleteFixup(Node* x) {
    while (x != root && !x->red) {
        if (x == x->par->l) {
            Node* w = x->par->r;
            if (w->red) {
                w->red = false;
                x->par->red = true;
                rotateLeft(x->par);
                w = x->par->r;
            }
            if (!w->l->red && !w->r->red) {
                w->red = true;
                x = x->par;
            } else {
                if (!w->r->red) {
                    w->l->red = false;
                    w->red = true;
                    rotateRight(w);
                    w = x->par->r;
                }
                w->red = x->par->red;
                x->par->red = false;
                w->r->red = false;
                rotateLeft(x->par);
                x = root;
            }
        } else {
            Node* w = x->par->l;
            if (w->red) {
                w->red = false;
                x->par->red = true;
                rotateRight(x->par);
                w = x->par->l;
            }
            if (!w->l->red && !w->r->red) {
                w->red = true;
                x = x->par;
            } else {
                if (!w->l->red) {
                    w->r->red = false;
                    w->red = true;
                    rotateLeft(w);
                    w = x->par->l;
                }
                w->red = x->par->red;
                x->par->red = false;
                w->l->red = false;
                rotateRight(x->par);
                x = root;
            }
        }
    }
    x->red = false;
}
