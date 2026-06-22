#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include <ctime>

using namespace std;

class Property
{
public:
    string name;
    int    price;
    int    baseRent;
    int    houses;
    bool   hasHotel;
    bool   mortgaged;
    int    housePrice;
    string colorGroup;
    void  *ownerPtr;   // we store owner as a void* to avoid circular include

    Property(string n, int price, int baseRent, string color, int housePrice)
    {
        name           = n;
        this->price     = price;
        this->baseRent  = baseRent;
        colorGroup     = color;
        this->housePrice= housePrice;
        houses         = 0;
        hasHotel       = false;
        mortgaged      = false;
        ownerPtr       = nullptr;   // nullptr means "no one owns this"
    }


    int getRent()
    {
        if (mortgaged) return 0;
        if (hasHotel)  return baseRent * 5;
        return baseRent * (houses + 1);
    }

    int getMortgageValue()
    {
        return price / 2;
    }

    bool buildHouse()
    {
        if (hasHotel)   return false;  // already at max
        if (houses < 4) { houses++;    return true; }
        if (houses == 4){ hasHotel = true; houses = 0; return true; }
        return false;
    }
};


class Player
{
public:
    string           name;
    int              balance;
    int              position;   // which square they're on (0–39)
    bool             inJail;
    int              jailTurns;
    bool             bankrupt;
    vector<Property*> properties; // list of properties this player owns

    Player(string n)
    {
        name      = n;
        balance   = 1500;   // classic Monopoly starting money
        position  = 0;
        inJail    = false;
        jailTurns = 0;
        bankrupt  = false;
    }

    bool pay(int amount)
    {
        if (balance < amount) return false;
        balance -= amount;
        return true;
    }

    void earn(int amount)
    {
        balance += amount;
    }

    void goToJail()
    {
        position  = 10;
        inJail    = true;
        jailTurns = 0;
        cout << "  *** " << name << " is sent to JAIL! ***\n";
    }

    void showStatus()
    {
        cout << "\n  [" << name << "]"
             << "   Money: $" << balance
             << "   Properties: " << (int)properties.size()
             << (inJail ? "   (IN JAIL)" : "") << "\n";

        for (int i = 0; i < (int)properties.size(); i++)
        {
            Property *p = properties[i];
            cout << "    - " << p->name
                 << "   Rent: $" << p->getRent()
                 << "   Houses: " << p->houses
                 << (p->hasHotel  ? " HOTEL"       : "")
                 << (p->mortgaged ? " [MORTGAGED]" : "") << "\n";
        }
    }
};


enum SquareType
{
    SQ_GO,
    SQ_PROPERTY,
    SQ_RAILROAD,
    SQ_TAX,
    SQ_JAIL,
    SQ_GO_TO_JAIL,
    SQ_FREE_PARKING,
    SQ_EVENT        // Chance + Community Chest
};


class Square
{
public:
    string     name;
    SquareType type;
    int        taxAmount;
    Property  *property;   // points to a Property object if this is a buyable square

    Square(string n, SquareType t, int tax = 0)
    {
        name      = n;
        type      = t;
        taxAmount = tax;
        property  = nullptr;
    }

    Square(Property *p, SquareType t = SQ_PROPERTY)
    {
        name      = p->name;
        type      = t;
        taxAmount = 0;
        property  = p;
    }
};



int rollDice(int &die1, int &die2)
{
    die1 = rand() % 6 + 1;
    die2 = rand() % 6 + 1;
    return die1 + die2;
}

void drawCard(Player &player)
{
    int card = rand() % 6;

    if (card == 0)
    {
        cout << "  CARD: Bank error in your favor — collect $50!\n";
        player.earn(50);
    }
    else if (card == 1)
    {
        cout << "  CARD: Doctor's fee — pay $50.\n";
        if (!player.pay(50)) player.bankrupt = true;
    }
    else if (card == 2)
    {
        cout << "  CARD: Second prize in beauty contest — collect $100!\n";
        player.earn(100);
    }
    else if (card == 3)
    {
        cout << "  CARD: Street repairs assessment — pay $100.\n";
        if (!player.pay(100)) player.bankrupt = true;
    }
    else if (card == 4)
    {
        cout << "  CARD: It's your birthday! Collect $200.\n";
        player.earn(200);
    }
    else
    {
        cout << "  CARD: Pay school fees — $150.\n";
        if (!player.pay(150)) player.bankrupt = true;
    }
}

void landOn(Player &player, Square &sq)
{
    cout << "  >> Landed on: " << sq.name << "\n";

    if (sq.type == SQ_GO)
    {
        cout << "  >> You landed right on GO! Collect $200.\n";
        player.earn(200);
    }
    else if (sq.type == SQ_FREE_PARKING)
    {
        cout << "  >> Free Parking — sit back and relax!\n";
    }
    else if (sq.type == SQ_JAIL)
    {
        if (!player.inJail)
            cout << "  >> Just visiting jail. Wave to the prisoners!\n";
    }
    else if (sq.type == SQ_GO_TO_JAIL)
    {
        player.goToJail();
    }
    else if (sq.type == SQ_TAX)
    {
        cout << "  >> " << sq.name << " — pay $" << sq.taxAmount << "\n";
        if (!player.pay(sq.taxAmount))
        {
            cout << "  >> " << player.name << " can't pay the tax! BANKRUPT!\n";
            player.bankrupt = true;
        }
    }
    else if (sq.type == SQ_EVENT)
    {
        drawCard(player);
    }
    else if (sq.type == SQ_PROPERTY || sq.type == SQ_RAILROAD)
    {
        Property *prop = sq.property;
        Player   *owner = (Player*)prop->ownerPtr;  // cast back from void*

        if (owner == nullptr)
        {
            cout << "  >> " << prop->name
                 << " is for sale!   Price: $" << prop->price << "\n";
            cout << "  >> Buy it? (y / n): ";
            char choice;
            cin >> choice;

            if (choice == 'y' || choice == 'Y')
            {
                if (player.pay(prop->price))
                {
                    prop->ownerPtr = &player;
                    player.properties.push_back(prop);
                    cout << "  >> " << player.name
                         << " bought " << prop->name << "!\n";
                }
                else
                {
                    cout << "  >> Not enough money! Need $" << prop->price
                         << " but only have $" << player.balance << "\n";
                }
            }
            else
            {
                cout << "  >> Passed on " << prop->name << ".\n";
            }
        }
        else if (owner != &player)
        {
            if (prop->mortgaged)
            {
                cout << "  >> " << prop->name
                     << " is mortgaged — no rent due.\n";
                return;
            }

            int rent = prop->getRent();
            cout << "  >> Owned by " << owner->name
                 << "   Rent: $" << rent << "\n";

            if (player.pay(rent))
            {
                owner->earn(rent);
                cout << "  >> Paid $" << rent << " to " << owner->name << "\n";
            }
            else
            {
                cout << "  >> " << player.name
                     << " can't pay rent — BANKRUPT!\n";
                player.bankrupt = true;

                for (int i = 0; i < (int)player.properties.size(); i++)
                    player.properties[i]->ownerPtr = nullptr;
                player.properties.clear();
            }
        }
        else
        {
            cout << "  >> You own " << prop->name
                 << "   Houses: " << prop->houses
                 << (prop->hasHotel ? " (HOTEL)" : "") << "\n";
        }
    }
}

void manageMenu(Player &player)
{
    if (player.bankrupt) return;

    cout << "\n  What would you like to do?\n";
    cout << "  (b) Build a house on a property\n";
    cout << "  (m) Mortgage a property for cash\n";
    cout << "  (s) Show my full status\n";
    cout << "  (n) Nothing — end my turn\n";
    cout << "  Choice: ";

    char choice;
    cin >> choice;

    if (choice == 'b')
    {
        if (player.properties.empty())
        {
            cout << "  >> You don't own any properties yet!\n";
            return;
        }

        cout << "  >> Your properties:\n";
        for (int i = 0; i < (int)player.properties.size(); i++)
        {
            Property *p = player.properties[i];
            cout << "     [" << i << "]  " << p->name
                 << "   Houses: " << p->houses
                 << (p->hasHotel ? " HOTEL" : "")
                 << "   Build cost: $" << p->housePrice << "\n";
        }

        cout << "  >> Enter number (-1 to cancel): ";
        int idx;
        cin >> idx;

        if (idx < 0 || idx >= (int)player.properties.size()) return;

        Property *chosen = player.properties[idx];

        if (chosen->colorGroup == "Rail")
        {
            cout << "  >> Can't build on railroads!\n";
            return;
        }
        if (chosen->mortgaged)
        {
            cout << "  >> Can't build on a mortgaged property!\n";
            return;
        }

        if (player.pay(chosen->housePrice))
        {
            if (chosen->buildHouse())
                cout << "  >> Built on " << chosen->name
                     << "   Houses: " << chosen->houses
                     << (chosen->hasHotel ? " -> HOTEL!" : "") << "\n";
            else
            {
                player.earn(chosen->housePrice);  // refund
                cout << "  >> Already has a hotel — nothing to build!\n";
            }
        }
        else
        {
            cout << "  >> Not enough money! Need $" << chosen->housePrice << "\n";
        }
    }

    else if (choice == 'm')
    {
        if (player.properties.empty())
        {
            cout << "  >> You don't own any properties yet!\n";
            return;
        }

        cout << "  >> Your properties:\n";
        for (int i = 0; i < (int)player.properties.size(); i++)
        {
            Property *p = player.properties[i];
            cout << "     [" << i << "]  " << p->name
                 << "   Gets you: $" << p->getMortgageValue()
                 << (p->mortgaged ? "   (already mortgaged)" : "") << "\n";
        }

        cout << "  >> Enter number (-1 to cancel): ";
        int idx;
        cin >> idx;

        if (idx < 0 || idx >= (int)player.properties.size()) return;

        Property *chosen = player.properties[idx];

        if (chosen->mortgaged)
        {
            cout << "  >> Already mortgaged!\n";
        }
        else
        {
            chosen->mortgaged = true;
            player.earn(chosen->getMortgageValue());
            cout << "  >> Mortgaged " << chosen->name
                 << " — received $" << chosen->getMortgageValue() << "\n";
        }
    }

    else if (choice == 's')
    {
        player.showStatus();
    }

    else
    {
        cout << "  >> Ending turn.\n";
    }
}

bool handleJail(Player &player)
{
    if (!player.inJail) return false;

    player.jailTurns++;
    cout << "  " << player.name << " is in jail  (turn "
         << player.jailTurns << " of 3)\n";

    cout << "  Pay $50 bail to get out? (y / n): ";
    char choice;
    cin >> choice;

    if (choice == 'y' || choice == 'Y')
    {
        if (player.pay(50))
        {
            player.inJail = false;
            cout << "  >> Bail paid! " << player.name << " is free.\n";
            return false;
        }
        else
        {
            cout << "  >> Can't afford $50 bail.\n";
        }
    }

    int d1, d2;
    int total = rollDice(d1, d2);
    cout << "  >> Rolling for doubles to escape: "
         << d1 << " + " << d2 << "\n";

    if (d1 == d2)
    {
        player.inJail = false;
        cout << "  >> DOUBLES! " << player.name
             << " escapes jail and moves " << total << "\n";
        return false;
    }

    if (player.jailTurns >= 3)
    {
        player.pay(50);
        player.inJail = false;
        cout << "  >> 3 turns done — " << player.name
             << " forced out, paid $50.\n";
        return false;
    }

    cout << "  >> " << player.name << " stays in jail.\n";
    return true;   // skip this turn
}

void playTurn(Player &player, vector<Square> &board)
{
    cout << "\n========================================\n";
    cout << "TURN:  " << player.name
         << "   Money: $" << player.balance
         << "   On: " << board[player.position].name << "\n";
    cout << "========================================\n";

    if (handleJail(player)) return;

    int die1, die2;
    int total  = rollDice(die1, die2);
    bool doubles = (die1 == die2);

    cout << "  [ROLL]   " << die1 << " + " << die2 << " = " << total;
    if (doubles) cout << "   (DOUBLES!)";
    cout << "\n";

    int oldPos      = player.position;
    player.position = (player.position + total) % 40;

    if (player.position < oldPos && !player.inJail)
    {
        player.earn(200);
        cout << "  >> Passed GO! Collected $200.\n";
    }

    cout << "  [MOVE]   Now on: " << board[player.position].name
         << "  (square " << player.position << ")\n";

    landOn(player, board[player.position]);
    if (player.bankrupt) return;

    manageMenu(player);

    if (doubles && !player.inJail && !player.bankrupt)
    {
        cout << "  >> Doubles! " << player.name << " gets one more roll.\n";

        total = rollDice(die1, die2);
        cout << "  [ROLL]   " << die1 << " + " << die2 << " = " << total << "\n";

        oldPos          = player.position;
        player.position = (player.position + total) % 40;

        if (player.position < oldPos)
        {
            player.earn(200);
            cout << "  >> Passed GO again! Collected $200.\n";
        }

        cout << "  [MOVE]   Now on: " << board[player.position].name << "\n";
        landOn(player, board[player.position]);
    }

    cout << "  [END]    " << player.name
         << "'s balance: $" << player.balance << "\n";
}

vector<Square> buildBoard(vector<Property> &props)
{

    vector<Square> b;
    b.push_back(Square("GO",               SQ_GO));         
    b.push_back(Square(&props[0]));                         
    b.push_back(Square("Community Chest",  SQ_EVENT));        
    b.push_back(Square(&props[1]));                         
    b.push_back(Square("Income Tax",       SQ_TAX, 200));     
    b.push_back(Square(&props[22],         SQ_RAILROAD));     
    b.push_back(Square(&props[2]));                           
    b.push_back(Square("Chance",           SQ_EVENT));        
    b.push_back(Square(&props[3]));                          
    b.push_back(Square(&props[4]));                           
    b.push_back(Square("Jail / Visiting",  SQ_JAIL));     
    b.push_back(Square(&props[5]));                          
    b.push_back(Square("Electric Company", SQ_EVENT));        
    b.push_back(Square(&props[6]));                           
    b.push_back(Square(&props[7]));                           
    b.push_back(Square(&props[23],         SQ_RAILROAD));     
    b.push_back(Square(&props[8]));                          
    b.push_back(Square("Community Chest",  SQ_EVENT));       
    b.push_back(Square(&props[9]));                          
    b.push_back(Square(&props[10]));                          
    b.push_back(Square("Free Parking",     SQ_FREE_PARKING)); 
    b.push_back(Square(&props[11]));                         
    b.push_back(Square("Chance",           SQ_EVENT));        
    b.push_back(Square(&props[12]));                         
    b.push_back(Square(&props[13]));                          
    b.push_back(Square(&props[24],         SQ_RAILROAD));     
    b.push_back(Square(&props[14]));                          
    b.push_back(Square(&props[15]));                          
    b.push_back(Square("Water Works",      SQ_EVENT));       
    b.push_back(Square(&props[16]));                      
    b.push_back(Square("Go To Jail",       SQ_GO_TO_JAIL)); 
    b.push_back(Square(&props[17]));                         
    b.push_back(Square(&props[18]));                         
    b.push_back(Square("Community Chest",  SQ_EVENT));       
    b.push_back(Square(&props[19]));                        
    b.push_back(Square(&props[25],         SQ_RAILROAD));    
    b.push_back(Square("Chance",           SQ_EVENT));       
    b.push_back(Square(&props[20]));                         
    b.push_back(Square("Luxury Tax",       SQ_TAX, 100));     
    b.push_back(Square(&props[21]));                        
    return b;
}

void showLeaderboard(vector<Player> &players)
{
    for (int i = 0; i < (int)players.size(); i++)
        for (int j = i + 1; j < (int)players.size(); j++)
            if (players[j].balance > players[i].balance)
                swap(players[i], players[j]);

    cout << "\n╔══════════════════════╗\n";
    cout << "║     LEADERBOARD      ║\n";
    cout << "╚══════════════════════╝\n";
    for (int i = 0; i < (int)players.size(); i++)
    {
        cout << "  " << (i + 1) << ".  " << players[i].name
             << "   $" << players[i].balance
             << "  (" << (int)players[i].properties.size() << " properties)\n";
    }
}


int main()
{
    srand((unsigned int)time(0));  // make dice different every run

    cout << "╔══════════════════════════════════╗\n";
    cout << "║         MONOPOLY  C++            ║\n";
    cout << "║  Usmanov  Ruslankyzy  Sunitdinov ║\n";
    cout << "╚══════════════════════════════════╝\n\n";

    int numPlayers = 0;
    while (numPlayers < 2 || numPlayers > 4)
    {
        cout << "How many players? (2 to 4): ";
        cin >> numPlayers;
    }
    cin.ignore();  // clear the leftover newline

    vector<Player> players;
    for (int i = 0; i < numPlayers; i++)
    {
        string name;
        cout << "Name for Player " << (i + 1) << ": ";
        getline(cin, name);
        if (name.empty()) name = "Player" + to_string(i + 1);
        players.push_back(Player(name));
    }

   vector<Property> props;
props.push_back(Property("Troy (Brown)", 60, 2, "Brown", 50));
props.push_back(Property("Cool Street (Brown)", 60, 4, "Brown", 50));

props.push_back(Property("Ithasa (LBlue)", 100, 6, "LBlue", 50));
props.push_back(Property("Sarvar Street (LBlue)", 100, 6, "LBlue", 50));
props.push_back(Property("Adelina Street (LBlue)", 120, 8, "LBlue", 50));

props.push_back(Property("Bekka Street (Pink)", 140, 10, "Pink", 100));
props.push_back(Property("Richard Dickinson (Pink)", 140, 10, "Pink", 100));
props.push_back(Property("Red Light Street (Pink)", 160, 12, "Pink", 100));

props.push_back(Property("Naruto Street (Orange)", 180, 14, "Orange", 100));
props.push_back(Property("Kamina Street (Orange)", 180, 14, "Orange", 100));
props.push_back(Property("Odyssey Street (Orange)", 200, 16, "Orange", 100));

props.push_back(Property("Clash Royale (Red)", 220, 18, "Red", 150));
props.push_back(Property("Incheon Street (Red)", 220, 18, "Red", 150));
props.push_back(Property("Swag Street (Red)", 240, 20, "Red", 150));

props.push_back(Property("Dolbayobs Street (Yellow)", 260, 22, "Yellow", 150));
props.push_back(Property("Uzbekistan (Yellow)", 260, 22, "Yellow", 150));
props.push_back(Property("Kyrgyzstan (Yellow)", 280, 24, "Yellow", 150));

props.push_back(Property("Mongolia (Green)", 300, 26, "Green", 200));
props.push_back(Property("Lox (Green)", 300, 26, "Green", 200));
props.push_back(Property("Samsung (Green)", 320, 28, "Green", 200));

props.push_back(Property("Tandir Samsa UF (DkBlue)", 350, 35, "DkBlue", 200));
props.push_back(Property("Blyadushnik (DkBlue)", 400, 50, "DkBlue", 200));

props.push_back(Property("Kulievo (Rail)", 200, 25, "Rail", 0));
props.push_back(Property("Katartal (Rail)", 200, 25, "Rail", 0));
props.push_back(Property("Abuela (Rail)", 200, 25, "Rail", 0));
props.push_back(Property("Zim Zalabimy (Rail)", 200, 25, "Rail", 0));
    vector<Square> board = buildBoard(props);

    cout << "\n  Everyone starts with $1500. Good luck!\n";
    cout << "  (Type q + Enter between rounds to quit early)\n\n";

    int round = 0;

    while (true)
    {
        round++;
        cout << "\n\n━━━━━━━━━━  ROUND " << round << "  ━━━━━━━━━━\n";

        for (int i = 0; i < (int)players.size(); i++)
        {
            if (!players[i].bankrupt)
                playTurn(players[i], board);
        }

        vector<Player> alive;
        for (int i = 0; i < (int)players.size(); i++)
            if (!players[i].bankrupt)
                alive.push_back(players[i]);
        players = alive;

        if ((int)players.size() <= 1)
        {
            cout << "\n╔══════════════════════════════╗\n";
            cout << "║          GAME OVER!          ║\n";
            cout << "╚══════════════════════════════╝\n";
            if (!players.empty())
                cout << "  WINNER: " << players[0].name
                     << " with $" << players[0].balance << "!\n";
            break;
        }

        cout << "\n  Press Enter for round " << (round + 1)
             << ", or type q + Enter to quit: ";
        string line;
        getline(cin, line);
        if (!line.empty() && (line[0] == 'q' || line[0] == 'Q'))
            break;
    }

    showLeaderboard(players);
    cout << "\n  Thanks for playing Monopoly C++!\n";
    cout << "  -- Usmanov  Ruslankyzy  Sunitdinov --\n\n";

    return 0;
}