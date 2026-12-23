
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define FILE_NAME "contacts.dat"

struct node {
    char name[50];
    char phone[20];
    char email[60];
    struct node *next;
};

struct node *head = NULL;

// Function declarations
void saveToFile(void);
void loadFromFile(void);
void freeList(void);
void addContact(void);
void displayContacts(void);
void searchOrUpdate(int mode);
void deleteContact(void);

// Read input safely
void readLine(const char *prompt, char *out, int size) {
    int c;

    while (1) {
        printf("%s", prompt);

        if (fgets(out, size, stdin) == NULL) {
            freeList();
            exit(0);
        }

        // Remove extra input if line is too long
        if (strchr(out, '\n') == NULL) {
            while ((c = getchar()) != '\n' && c != EOF);
        }

        out[strcspn(out, "\n")] = '\0';

        if (out[0] != '\0')
            return;

        printf("This field cannot be empty.\n");
    }
}

// Check phone number
int validPhone(const char *p) {
    int digits = 0;

    if (*p == '+')
        p++;

    for (; *p; p++, digits++) {
        if (!isdigit((unsigned char)*p))
            return 0;
    }

    return digits >= 7 && digits <= 15;
}

// Check email address
int validEmail(const char *e) {
    const char *at = strchr(e, '@');
    const char *dot = strrchr(e, '.');

    return at && at != e &&
           dot && dot > at + 1 &&
           dot[1] != '\0';
}

// Compare names without case sensitivity
int sameName(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) !=
            tolower((unsigned char)*b))
            return 0;

        a++;
        b++;
    }

    return *a == *b;
}

// Find a contact by name
struct node *findContact(const char *name) {
    struct node *temp = head;

    while (temp != NULL && !sameName(temp->name, name)) {
        temp = temp->next;
    }

    return temp;
}

// Read input until it is valid
void readValid(const char *prompt, char *out, int size,
               int (*isValid)(const char *)) {

    while (1) {
        readLine(prompt, out, size);

        if (isValid(out))
            return;

        printf("Invalid value, please try again.\n");
    }
}

// Display one contact
void printContact(const struct node *c) {
    printf("\nName : %s\n", c->name);
    printf("Phone: %s\n", c->phone);
    printf("Email: %s\n", c->email);
    printf("----------------------\n");
}

// Insert a node at the end
void appendNode(struct node *newnode) {
    struct node **link = &head;

    while (*link != NULL) {
        link = &(*link)->next;
    }

    newnode->next = NULL;
    *link = newnode;
}

// Add a new contact
void addContact(void) {
    struct node *newnode = calloc(1, sizeof *newnode);

    if (newnode == NULL) {
        printf("Memory allocation failed!\n");
        return;
    }

    readLine("Enter Name: ", newnode->name,
             sizeof newnode->name);

    // Check duplicate name
    if (findContact(newnode->name) != NULL) {
        printf("A contact with this name already exists.\n");
        free(newnode);
        return;
    }

    readValid("Enter Phone: ", newnode->phone,
              sizeof newnode->phone, validPhone);

    readValid("Enter Email: ", newnode->email,
              sizeof newnode->email, validEmail);

    appendNode(newnode);

    saveToFile();

    printf("Contact added successfully!\n");
}

// Display all contacts
void displayContacts(void) {
    struct node *temp;

    if (head == NULL) {
        printf("No contacts found.\n");
        return;
    }

    printf("\n--- SAVED CONTACTS ---\n");

    for (temp = head; temp != NULL; temp = temp->next) {
        printContact(temp);
    }
}

// Search or update a contact
// mode = 0 means search
// mode = 1 means update
void searchOrUpdate(int mode) {
    char target[50];
    struct node *found;

    if (mode == 1)
        readLine("Enter Name to Update: ",
                 target, sizeof target);
    else
        readLine("Enter Name to Search: ",
                 target, sizeof target);

    found = findContact(target);

    if (found == NULL) {
        printf("Contact not found.\n");
        return;
    }

    printContact(found);

    if (mode == 1) {
        readValid("Enter New Phone: ", found->phone,
                  sizeof found->phone, validPhone);

        readValid("Enter New Email: ", found->email,
                  sizeof found->email, validEmail);

        saveToFile();

        printf("Contact updated successfully!\n");
    }
}

// Delete a contact
void deleteContact(void) {
    char target[50];

    struct node **link = &head;
    struct node *victim;

    readLine("Enter Name to Delete: ",
             target, sizeof target);

    // Find the matching contact
    while (*link != NULL &&
           !sameName((*link)->name, target)) {

        link = &(*link)->next;
    }

    if (*link == NULL) {
        printf("Contact not found.\n");
        return;
    }

    // Remove the node
    victim = *link;
    *link = victim->next;

    free(victim);

    saveToFile();

    printf("Contact deleted successfully!\n");
}

// Save contact data without saving pointer addresses
#define DATA_SIZE (sizeof(struct node) - sizeof(struct node *))

void saveToFile(void) {
    struct node *temp;
    int ok = 1;

    FILE *fp = fopen(FILE_NAME, "wb");

    if (fp == NULL) {
        perror("Error opening file for saving");
        return;
    }

    for (temp = head; temp != NULL && ok;
         temp = temp->next) {

        ok = fwrite(temp, DATA_SIZE, 1, fp) == 1;
    }

    if (fclose(fp) != 0 || !ok) {
        printf("Warning: contacts could not be saved.\n");
    }
}

// Load previously saved contacts
void loadFromFile(void) {
    struct node *newnode;

    FILE *fp = fopen(FILE_NAME, "rb");

    if (fp == NULL)
        return;

    while ((newnode = calloc(1, sizeof *newnode)) != NULL) {

        if (fread(newnode, DATA_SIZE, 1, fp) != 1) {
            free(newnode);
            break;
        }

        appendNode(newnode);
    }

    fclose(fp);
}

// Free allocated memory
void freeList(void) {
    while (head != NULL) {
        struct node *temp = head;

        head = head->next;

        free(temp);
    }
}

// Main function
int main(void) {
    char input[10];

    // Load saved contacts at startup
    loadFromFile();

    while (1) {
        printf("\n=== CONTACT MANAGEMENT SYSTEM ===\n");
        printf("1. Add Contact\n");
        printf("2. Display Contacts\n");
        printf("3. Search Contact\n");
        printf("4. Update Contact\n");
        printf("5. Delete Contact\n");
        printf("6. Exit\n");

        readLine("Enter your choice: ",
                 input, sizeof input);

        switch (strtol(input, NULL, 10)) {

            case 1:
                addContact();
                break;

            case 2:
                displayContacts();
                break;

            case 3:
                searchOrUpdate(0);
                break;

            case 4:
                searchOrUpdate(1);
                break;

            case 5:
                deleteContact();
                break;

            case 6:
                saveToFile();
                freeList();

                printf("Contacts saved. Exiting...\n");
                return 0;

            default:
                printf("Invalid choice! Please enter 1-6.\n");
        }
    }

    return 0;
}
