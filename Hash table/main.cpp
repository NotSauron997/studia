

#include <iostream>
#include <string>
#include <string.h>
using namespace std;
#define MAX 2137
struct lista {
    string dane;
    lista* next;
    lista* prev;
};
void dodaj(string& dane, lista** tab, int& suma) {
    if(tab[suma] == NULL){
        tab[suma] = new lista;
        tab[suma]->dane = dane;
        tab[suma]->next = NULL;
        tab[suma]->prev = NULL;
    }
    else {
        lista* temp = new lista;
        temp->dane = dane;
        temp->next = tab[suma];
        temp->prev = NULL;
        tab[suma]->prev = temp;
        tab[suma] = temp;
    }    
}
void usun(string& dane, lista** tab, int& suma) {
    int check = 0;
    if (tab[suma] == NULL) check = 1;
    if (check == 0) {
        lista* temp = tab[suma];
        if (tab[suma]->next == NULL && tab[suma]->dane == dane) {
            tab[suma] = NULL;
        }
        else {
            while (temp != NULL) {
                lista* holder = temp->prev;
                lista* holder2 = temp->next;
                if (temp->prev == NULL && temp->next == NULL && temp->dane == dane) {
                    tab[suma] = NULL;
                    break;
                }
                else if (temp->prev == NULL && temp->dane == dane) {
                    temp = NULL;
                    holder2->prev = NULL;
                    tab[suma] = holder2;
                }
                else if (temp->next == NULL && temp->dane == dane) {
                    holder->next = NULL;
                    temp = NULL;
                }
                else if (temp->dane == dane) {
                    holder2->prev = holder;
                    holder->next = holder2;
                }
                temp = holder2;
            }
        }
    }
}
int szukaj(string& dane, lista** tab, int& suma) {
    int ilosc = 0;
    if (tab[suma] == NULL) ilosc = 0;
    else {
        lista* holder = tab[suma];
        while (holder != NULL) {
            if (holder->dane == dane) ilosc++;
            holder = holder->next;
        }
    }
    return ilosc;
}
int sumuj(string komenda) {
    int suma = 0;
    for (int i = 0; i < komenda.length(); i++) {
        suma = suma + komenda[i];
    }
    return suma % MAX;
}

int main(){
    lista** head = new lista* [MAX];
    for (int i = 0; i < MAX; i++) {
        head[i] = NULL;
    }
    string dane;
    string komenda;
    int suma = 0;
    char znak;
    while (cin) {
        cin >> komenda;
        znak = komenda[0];
        switch (znak) {
            case '?':
                komenda.erase(0, 1);
                suma = sumuj(komenda);
                cout << szukaj(komenda, head, suma) << '\n';
            break;
            case '-':
                komenda.erase(0, 1);
                suma = sumuj(komenda);
                usun(komenda, head, suma);
            break;
            default:
                if (znak == 'q' && komenda.size() == 1) {
                    for (int i = 0; i < MAX; i++) {
                        lista* holder = head[i];
                        while (holder != NULL) {
                            lista* temp = holder->next;
                            delete holder;
                            holder = temp;
                        }
                    }
                    exit(1);
                }
                else {
                    suma = sumuj(komenda);
                    dodaj(komenda, head, suma);
                }
            break;

        }
    }
    return 0;
}

