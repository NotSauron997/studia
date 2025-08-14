#include <iostream>
#include <string>
#define alfabet 26
using namespace std;
struct trieNode {
    trieNode* child[alfabet];
    bool isWord;
    string tlumaczenie;
};
trieNode* getNode() {
    trieNode* node = new trieNode;
    node->isWord = false;
    node->tlumaczenie = "-";
    for (int i = 0; i < alfabet; i++) {
        node->child[i] = NULL;
    }
    return node;
}
void dodaj(trieNode* root, string a, string b) {
    trieNode* curr = root;
    for (int i = 0; i < a.size(); i++) {
        int index = a[i] - 'a';
        if (!curr->child[index]) {
            curr->child[index] = getNode();
        }
        curr = curr->child[index];
    }
    curr->isWord = true;
    curr->tlumaczenie = b;
}
string szukaj(trieNode* root, string a) {
    trieNode* curr = root;
    for (int i = 0; i < a.size(); i++) {
        int index = a[i] - 'a';
        if (!curr->child[index]) {
            return "-";
        }
        curr = curr->child[index];
    }
    return curr->tlumaczenie;
}
void dig(trieNode* root) {
    if (root->isWord == true) cout << root->tlumaczenie << endl;
    for (int i = 0; i < alfabet; i++) {
        if (root->child[i] != NULL) {
            dig(root->child[i]);
        }
    }
}
void showALL(trieNode* root, string a) {
    int check = 1;
    trieNode* curr = root;
    for (int i = 0; i < a.size(); i++) {
        int index = a[i] - 'a';
        if (!curr->child[index]) {
            cout << "-" << endl;
            check = 0;
            break;
        }
        curr = curr->child[index];
    }
    if(check) dig(curr);
}
void free(trieNode* root) {
    trieNode* curr;
    trieNode* temp;
    curr = root;
    for (int i = 0; i < alfabet; i++) {
        if (curr->child != NULL) {
            temp = curr->child[i];
            free(temp);
        }

    }
    delete curr;
}
int main(){
    string slowo, tlumaczenie;
    char komenda;
    trieNode* root = getNode();
    while (cin>>komenda) {
        switch (komenda) {
            case '+':
                cin >> slowo >> tlumaczenie;
                dodaj(root, slowo, tlumaczenie);
            break;
            case '?':
                cin >> slowo;
                cout << szukaj(root, slowo) << endl;
            break;
            case '*':
                cin >> slowo;
                showALL(root, slowo);
            break;
        }
    }
    free(root);
    return 0;
}

