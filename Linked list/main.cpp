#include <iostream>
using namespace std;
struct lista {
    int dane;
    lista* next;
};
void dodaj(lista** head, lista** tail, int key) {
    if (*head == NULL) {
        *head = (lista*)malloc(sizeof(lista));
        (*head)->dane = key;
        (*head)->next = NULL;
        //lista* tail = *head;
    }
    else {
        lista* curr = *head;
        while (curr->next != NULL) {
            curr = curr->next;
        }
        curr->next = (lista*)malloc(sizeof(lista));
        curr->next->dane = key;
        curr->next->next = NULL;
        
        /*lista* curr = *tail;
        *head = (lista*)malloc(sizeof(lista));
        (*head)->dane = key;
        (*head)->next = NULL;
        lista* tail = *head;*/
    }
}
void usun(lista** head) {
    lista* curr = NULL;
    if (*head != NULL) {
        curr = (*head)->next;
        free(*head);
        *head = curr;
    }
}
void szukaj(lista** head, int key) {
    lista* curr = *head;
    int indeks = 0, check = 0;
    if (*head == NULL) cout << -1 << endl;
    else {
        while (curr != NULL) {
            if (curr->dane == key) {
                cout << indeks << endl;
                check = 1;
                break;
            }
            else {
                curr = curr->next;
                indeks++;
            }
        }
        if(check == 0)cout << -1 << endl;
    }
}
void wyswietl(lista** head) {
    lista* curr = *head;
    while (curr->next != NULL) {
        curr = curr->next;
        cout << curr->dane << endl;
    }
}

void zwolnij(lista** head) {
    while ((*head)->next != NULL) {
        usun(head);
    }
    usun(head);
}
int main()
{
    char znak;
    int key, koniec = 0;
    lista* tail;
    lista* head;
    head = NULL;
    while (koniec == 0) {
        cin >> znak;
        switch (znak) {
        case 'i':
            cin >> key;
            dodaj(&head, &tail, key);
            break;
        case 'd':
            usun(&head);
            break;
        case 's':
            cin >> key;
            szukaj(&head, key);
            break;
        case 'q':
            zwolnij(&head);
            koniec = 1;
            break;
        }
    }
    return 0;
}

