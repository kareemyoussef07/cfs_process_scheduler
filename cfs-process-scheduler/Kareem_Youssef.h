// OWNER: Kareem Youssef
#pragma once

inline Process* RBTree::extractMin() {
    if (leftmost == NIL) return nullptr;
    Process* extractedProcess = leftmost->p;
    remove(leftmost);
    return extractedProcess;
}

inline void RBTree::remove(Node* nodeToDelete) {
    if (nodeToDelete == leftmost)
        leftmost = (nodeToDelete->r != NIL) ? minimum(nodeToDelete->r) : nodeToDelete->par;
    Node* splicedNode = nodeToDelete;
    Node* replacementNode;
    bool splicedNodeWasRed = splicedNode->red;
    if (nodeToDelete->l == NIL) {
        replacementNode = nodeToDelete->r;
        transplant(nodeToDelete, nodeToDelete->r);
    } else if (nodeToDelete->r == NIL) {
        replacementNode = nodeToDelete->l;
        transplant(nodeToDelete, nodeToDelete->l);
    } else {
        splicedNode = minimum(nodeToDelete->r);
        splicedNodeWasRed = splicedNode->red;
        replacementNode = splicedNode->r;
        if (splicedNode->par == nodeToDelete) replacementNode->par = splicedNode;
        else {
            transplant(splicedNode, splicedNode->r);
            splicedNode->r = nodeToDelete->r;
            splicedNode->r->par = splicedNode;
        }
        transplant(nodeToDelete, splicedNode);
        splicedNode->l = nodeToDelete->l;
        splicedNode->l->par = splicedNode;
        splicedNode->red = nodeToDelete->red;
    }
    if (!splicedNodeWasRed) deleteFixup(replacementNode);
    delete nodeToDelete;
    sz--;
}

inline Node* RBTree::minimum(Node* current) const {
    while (current->l != NIL) current = current->l;
    return current;
}

inline void RBTree::transplant(Node* oldNode, Node* replacementNode) {
    if (oldNode->par == NIL) root = replacementNode;
    else if (oldNode == oldNode->par->l) oldNode->par->l = replacementNode;
    else oldNode->par->r = replacementNode;
    replacementNode->par = oldNode->par; 
}

inline void RBTree::deleteFixup(Node* current) {
    while (current != root && !current->red) {
        if (current == current->par->l) {
            Node* sibling = current->par->r;
            if (sibling->red) {
                sibling->red = false;
                current->par->red = true;
                rotateLeft(current->par);
                sibling = current->par->r;
            }
            if (!sibling->l->red && !sibling->r->red) {
                sibling->red = true;
                current = current->par;
            } else {
                if (!sibling->r->red) {
                    sibling->l->red = false;
                    sibling->red = true;
                    rotateRight(sibling);
                    sibling = current->par->r;
                }
                sibling->red = current->par->red;
                current->par->red = false;
                sibling->r->red = false;
                rotateLeft(current->par);
                current = root;
            }
        } else {
            Node* sibling = current->par->l;
            if (sibling->red) {
                sibling->red = false;
                current->par->red = true;
                rotateRight(current->par);
                sibling = current->par->l;
            }
            if (!sibling->l->red && !sibling->r->red) {
                sibling->red = true;
                current = current->par;
            } else {
                if (!sibling->l->red) {
                    sibling->r->red = false;
                    sibling->red = true;
                    rotateLeft(sibling);
                    sibling = current->par->l;
                }
                sibling->red = current->par->red;
                current->par->red = false;
                sibling->l->red = false;
                rotateRight(current->par);
                current = root;
            }
        }
    }
    current->red = false;
}
