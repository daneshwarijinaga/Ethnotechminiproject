#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SEATS 50
struct Bus { int id; char source[30]; char dest[30]; float fare; int available; };
struct Booking { int bookingID; int busID; int seat; char name[30]; char phone[12]; char date[15]; float paid; int cancelled; float refund; };
char busFile[] = "buses.dat";
char bookFile[] = "bookings.dat";
void menu();
void clear();
void initBuses();
void showBuses();
void showSeats();
void bookTicket();
void cancelTicket();
void viewStatus();
void printTicket();
int seatBooked(int bus, int seat);
int nextID();
int main() {
    initBuses();
    int ch;
    do {
        menu();
        scanf("%d", &ch);
        clear();
        if(ch == 1) showBuses();
        else if(ch == 2) showSeats();
        else if(ch == 3) bookTicket();
        else if(ch == 4) cancelTicket();
        else if(ch == 5) viewStatus();
        else if(ch == 6) printTicket();
        else if(ch == 7) printf("\nExiting... Data saved.\n");
        else printf("Invalid! Choose 1-7.\n");
        if(ch != 7) { printf("\nPress Enter..."); clear(); }
    } while(ch != 7);
    return 0;
}
void menu() {
    printf("\n======= BUS RESERVATION =======\n");
    printf("1. Show Buses\n2. Available Seats\n3. Book Ticket\n4. Cancel Ticket (80%%/50%%)\n5. View Booking\n6. Print Ticket\n7. Exit\nChoice: ");
}
void clear() {
    int c;
    while((c = getchar()) != '\n' && c != EOF);
}
void initBuses() {
    FILE *f = fopen(busFile, "rb");
    if(f != NULL) { fclose(f); return; }
    struct Bus defaultBuses[] = {
        {101, "DELHI", "MUMBAI", 1500.00, SEATS},
        {102, "MUMBAI", "BANGALORE", 1200.00, SEATS},
        {103, "DELHI", "CHENNAI", 1800.00, SEATS},
        {104, "BANGALORE", "HYDERABAD", 800.00, SEATS},
        {105, "KOLKATA", "DELHI", 1400.00, SEATS}
    };
    f = fopen(busFile, "wb");
    for(int i = 0; i < 5; i++)
        fwrite(&defaultBuses[i], sizeof(struct Bus), 1, f);
    fclose(f);
    printf("Default buses loaded!\n");
}
int seatBooked(int bus, int seat) {
    FILE *f = fopen(bookFile, "rb");
    if(!f) return 0;
    struct Booking bk;
    while(fread(&bk, sizeof(struct Booking), 1, f))
        if(bk.busID == bus && bk.seat == seat && bk.cancelled == 0)
            { fclose(f); return 1; }
    fclose(f);
    return 0;
}
int nextID() {
    int max = 1000;
    FILE *f = fopen(bookFile, "rb");
    if(!f) return 1001;
    struct Booking bk;
    while(fread(&bk, sizeof(struct Booking), 1, f))
        if(bk.bookingID > max) max = bk.bookingID;
    fclose(f);
    return max + 1;
}
void showBuses() {
    FILE *f = fopen(busFile, "rb");
    if(!f) { printf("No buses.\n"); return; }
    struct Bus b;
    printf("\nID  Source            Destination        Fare     Seats\n");
    printf("-------------------------------------------------------\n");
    while(fread(&b, sizeof(struct Bus), 1, f))
        printf("%-4d %-17s %-18s Rs.%-6.2f %d\n", b.id, b.source, b.dest, b.fare, b.available);
    fclose(f);
}
void showSeats() {
    int id, exists = 0;
    printf("Bus ID: "); scanf("%d", &id);
    FILE *f = fopen(busFile, "rb");
    struct Bus b;
    while(fread(&b, sizeof(struct Bus), 1, f))
        if(b.id == id) exists = 1;
    fclose(f);
    if(!exists) { printf("No such bus.\n"); return; }
    printf("\nSeat Map (XXX=Booked, #=Available)\n");
    for(int i = 1; i <= SEATS; i++) {
        if(seatBooked(id, i)) printf(" XXX");
        else printf(" %3d", i);
        if(i % 10 == 0) printf("\n");
    }
    printf("\n");
}
void bookTicket() {
    showBuses();
    int bus, seat, exists = 0;
    float fare = 0;
    printf("Bus ID: "); scanf("%d", &bus);
    FILE *f = fopen(busFile, "rb");
    struct Bus b;
    while(fread(&b, sizeof(struct Bus), 1, f)) {
        if(b.id == bus) { exists = 1; fare = b.fare; }
    }
    fclose(f);
    if(!exists) { printf("Invalid bus.\n"); return; }
    showSeats();
    printf("Seat (1-%d): ", SEATS); scanf("%d", &seat);
    if(seat < 1 || seat > SEATS) { printf("Invalid seat.\n"); return; }
    if(seatBooked(bus, seat)) { printf("Seat booked!\n"); return; }
    struct Booking bk;
    bk.bookingID = nextID();
    bk.busID = bus;
    bk.seat = seat;
    bk.cancelled = 0;
    bk.paid = fare;
    bk.refund = 0;
    clear();
    printf("Name: "); fgets(bk.name, 30, stdin); bk.name[strcspn(bk.name,"\n")] = 0;
    printf("Phone: "); fgets(bk.phone, 12, stdin); bk.phone[strcspn(bk.phone,"\n")] = 0;
    printf("Date (DD/MM/YYYY): "); fgets(bk.date, 15, stdin); bk.date[strcspn(bk.date,"\n")] = 0;
    f = fopen(bookFile, "ab");
    fwrite(&bk, sizeof(struct Booking), 1, f);
    fclose(f);
    f = fopen(busFile, "rb+");
    while(fread(&b, sizeof(struct Bus), 1, f)) {
        if(b.id == bus) {
            b.available--;
            fseek(f, -sizeof(struct Bus), SEEK_CUR);
            fwrite(&b, sizeof(struct Bus), 1, f);
            break;
        }
    }
    fclose(f);
    printf("\n*** BOOKED! Booking ID: %d | Paid: Rs.%.2f ***\n", bk.bookingID, fare);
}
void cancelTicket() {
    int id, found = 0, busID;
    printf("Booking ID: "); scanf("%d", &id);
    FILE *f = fopen(bookFile, "rb");
    FILE *temp = fopen("temp.dat", "wb");
    if(!f || !temp) { printf("Error!\n"); return; }
    struct Booking bk;
    while(fread(&bk, sizeof(struct Booking), 1, f)) {
        if(bk.bookingID == id && bk.cancelled == 0) {
            found = 1;
            busID = bk.busID;
            int hours;
            printf("Hours before departure: "); scanf("%d", &hours);
            if(hours >= 24) bk.refund = bk.paid * 0.80;
            else bk.refund = bk.paid * 0.50;
            bk.cancelled = 1;
            printf("Refund: Rs.%.2f\n", bk.refund);
        }
        fwrite(&bk, sizeof(struct Booking), 1, temp);
    }
    fclose(f); fclose(temp);
    remove(bookFile); rename("temp.dat", bookFile);
    if(found) {
        FILE *bf = fopen(busFile, "rb+");
        struct Bus b;
        while(fread(&b, sizeof(struct Bus), 1, bf)) {
            if(b.id == busID) {
                b.available++;
                fseek(bf, -sizeof(struct Bus), SEEK_CUR);
                fwrite(&b, sizeof(struct Bus), 1, bf);
                break;
            }
        }
        fclose(bf);
        printf("Cancelled!\n");
    } else printf("Not found or already cancelled.\n");
}
void viewStatus() {
    int id;
    printf("Booking ID: "); scanf("%d", &id);
    FILE *f = fopen(bookFile, "rb");
    if(!f) { printf("No bookings.\n"); return; }
    struct Booking bk;
    while(fread(&bk, sizeof(struct Booking), 1, f)) {
        if(bk.bookingID == id) {
            printf("\n====== STATUS ======\n");
            printf("ID: %d | Bus: %d | Seat: %d\n", bk.bookingID, bk.busID, bk.seat);
            printf("Passenger: %s | Phone: %s | Date: %s\n", bk.name, bk.phone, bk.date);
            printf("Paid: Rs.%.2f | Status: %s\n", bk.paid, bk.cancelled ? "CANCELLED" : "CONFIRMED");
            if(bk.cancelled) printf("Refund: Rs.%.2f\n", bk.refund);
            printf("===================\n");
            fclose(f); return;
        }
    }
    printf("Not found.\n");
    fclose(f);
}
void printTicket() {
    int id;
    printf("Booking ID: "); scanf("%d", &id);
    FILE *f = fopen(bookFile, "rb");
    if(!f) { printf("No bookings.\n"); return; }
    struct Booking bk;
    while(fread(&bk, sizeof(struct Booking), 1, f)) {
        if(bk.bookingID == id) {
            printf("\n================================\n");
            printf("      BUS RESERVATION TICKET      \n");
            printf("================================\n");
            printf("Booking ID    : %d\n", bk.bookingID);
            printf("Bus ID        : %d\n", bk.busID);
            printf("Seat Number   : %d\n", bk.seat);
            printf("Passenger     : %s\n", bk.name);
            printf("Phone         : %s\n", bk.phone);
            printf("Travel Date   : %s\n", bk.date);
            printf("Amount Paid   : Rs.%.2f\n", bk.paid);
            printf("Status        : %s\n", bk.cancelled ? "CANCELLED" : "CONFIRMED");
            printf("================================\n");
            printf("       THANK YOU! SAFE JOURNEY    \n");
            printf("================================\n");
            fclose(f); return;
        }
    }
    printf("Not found.\n");
    fclose(f);
}