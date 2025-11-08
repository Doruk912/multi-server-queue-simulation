#include <iostream>
#include <vector>
#include <queue>
#include <random>
#include <iomanip>
#include <algorithm>

using namespace std;

// ==================== CONFIGURATION CONSTANTS ====================
// ****** MODIFY THESE CONSTANTS TO CHANGE SIMULATION PARAMETERS ******

const int MIN_INTERARRIVAL_TIME = 1;    // Minimum time between customer arrivals (minutes)
const int MAX_INTERARRIVAL_TIME = 5;    // Maximum time between customer arrivals (minutes)
const int MIN_SERVICE_TIME = 2;         // Minimum service time (minutes)
const int MAX_SERVICE_TIME = 8;         // Maximum service time (minutes)
const int SERVER_COUNT = 2;             // Number of servers in the call center
const int SIMULATION_TIME = 100;        // Total simulation time (minutes)
const int DISPLAY_INTERVAL = 10;        // Statistics display interval (minutes)

// ==================== Customer Class ====================
class Customer {
private:
    static int nextId;
public:
    int id;
    int arrivalTime;
    int serviceTime;
    int startServiceTime;
    int endServiceTime;
    int waitTime;
    int serverId;  // Track which server served this customer

    Customer(int arrival, int service = 0)
        : id(nextId++), arrivalTime(arrival), serviceTime(service),
          startServiceTime(-1), endServiceTime(-1), waitTime(0), serverId(-1) {}

    void assignService(int currentTime, int service, int serverNum) {
        startServiceTime = currentTime;
        serviceTime = service;
        endServiceTime = currentTime + service;
        waitTime = currentTime - arrivalTime;
        serverId = serverNum;
    }
};

int Customer::nextId = 1;

// ==================== Event Class ====================
class Event {
public:
    enum Type { ARRIVAL, DEPARTURE };
    Type type;
    int time;
    Customer* customer;
    int serverId;

    Event(Type t, int tm, Customer* c, int sid = -1)
        : type(t), time(tm), customer(c), serverId(sid) {}

    bool operator<(const Event& other) const {
        if (time == other.time) {
            // Process departures before arrivals at the same time
            return type > other.type;
        }
        return time > other.time; // Min heap
    }
};

// ==================== Server Class ====================
class Server {
public:
    int id;
    bool busy;
    Customer* currentCustomer;
    int totalServiceTime;
    int idleTime;
    int customersServed;

    Server(int serverId) : id(serverId), busy(false),
                           currentCustomer(nullptr),
                           totalServiceTime(0), idleTime(0),
                           customersServed(0) {}

    void assignCustomer(Customer* customer) {
        busy = true;
        currentCustomer = customer;
    }

    void releaseCustomer() {
        if (currentCustomer) {
            totalServiceTime += currentCustomer->serviceTime;
            customersServed++;
        }
        busy = false;
        currentCustomer = nullptr;
    }

    bool isAvailable() const {
        return !busy;
    }
};

// ==================== Statistics Class ====================
class Statistics {
public:
    int clock;
    int arrivalsInSystem;
    int customersInService;
    int customersWaiting;
    int serversIdle;
    int serversActive;

    Statistics() : clock(0), arrivalsInSystem(0), customersInService(0),
                   customersWaiting(0), serversIdle(0), serversActive(0) {}
};

// ==================== Call Center Simulation ====================
class CallCenter {
private:
    int numServers;
    int simulationTime;
    vector<Server*> servers;
    priority_queue<Event> FEL; // Future Event List
    queue<Customer*> waitingList;
    vector<int> interArrivalTimes;
    vector<int> serviceTimes;
    vector<Statistics> statisticsTable;
    vector<Customer*> allCustomers;

    // Statistics
    int totalCustomersServed;
    int totalCustomersArrived;
    double totalWaitTime;
    double totalServiceTime;
    int maxQueueLength;
    int totalSystemTime;

    random_device rd;
    mt19937 gen;

public:
    CallCenter(int servers, int simTime)
        : numServers(servers), simulationTime(simTime),
          totalCustomersServed(0), totalCustomersArrived(0),
          totalWaitTime(0), totalServiceTime(0), maxQueueLength(0),
          totalSystemTime(0), gen(rd()) {

        // Initialize servers
        for (int i = 0; i < numServers; i++) {
            this->servers.push_back(new Server(i + 1));
        }
    }

    ~CallCenter() {
        for (auto server : servers) delete server;
        for (auto customer : allCustomers) delete customer;
    }

    // Generate inter-arrival times using uniform distribution - TABULAR FORMAT
    void generateInterArrivalTimes() {
        int totalTime = 0;
        uniform_int_distribution<> dist(MIN_INTERARRIVAL_TIME, MAX_INTERARRIVAL_TIME);

        cout << "\n" << string(70, '=') << endl;
        cout << "INTER-ARRIVAL TIMES GENERATION" << endl;
        cout << string(70, '=') << endl;
        cout << "Distribution: UNIFORM [" << MIN_INTERARRIVAL_TIME << ", "
             << MAX_INTERARRIVAL_TIME << "] minutes" << endl;
        cout << string(70, '-') << endl;
        cout << left << setw(15) << "Customer ID"
             << setw(20) << "Inter-arrival"
             << setw(20) << "Cumulative Time" << endl;
        cout << string(70, '-') << endl;

        // Generate customers until simulation time is reached
        while (totalTime < simulationTime) {
            int interArrival = dist(gen);
            interArrivalTimes.push_back(interArrival);
            totalTime += interArrival;

            cout << left << setw(15) << interArrivalTimes.size()
                 << setw(20) << (to_string(interArrival) + " min")
                 << setw(20) << (to_string(totalTime) + " min") << endl;
        }

        cout << string(70, '-') << endl;
        cout << "Total customers to arrive: " << interArrivalTimes.size() << endl;
        cout << string(70, '=') << endl;
    }

    // Generate service times using uniform distribution - TABULAR FORMAT
    void generateServiceTimes() {
        uniform_int_distribution<> dist(MIN_SERVICE_TIME, MAX_SERVICE_TIME);

        // Generate service times for all potential customers
        int numCustomers = interArrivalTimes.size();

        cout << "\n" << string(50, '=') << endl;
        cout << "SERVICE TIMES GENERATION" << endl;
        cout << string(50, '=') << endl;
        cout << "Distribution: UNIFORM [" << MIN_SERVICE_TIME << ", "
             << MAX_SERVICE_TIME << "] minutes" << endl;
        cout << string(50, '-') << endl;
        cout << left << setw(20) << "Customer ID"
             << setw(25) << "Service Time" << endl;
        cout << string(50, '-') << endl;

        for (int i = 0; i < numCustomers; i++) {
            int service = dist(gen);
            serviceTimes.push_back(service);

            cout << left << setw(20) << (i + 1)
                 << setw(25) << (to_string(service) + " minutes") << endl;
        }

        cout << string(50, '-') << endl;
        cout << "Total service times generated: " << serviceTimes.size() << endl;
        cout << string(50, '=') << endl;
    }

    // Initialize FEL with arrival events
    void initializeFEL() {
        int arrivalTime = 0;

        cout << "\n" << string(70, '=') << endl;
        cout << "INITIALIZING FUTURE EVENT LIST (FEL)" << endl;
        cout << string(70, '=') << endl;

        for (size_t i = 0; i < interArrivalTimes.size(); i++) {
            arrivalTime += interArrivalTimes[i];
            if (arrivalTime >= simulationTime) {
                cout << "Stopping at customer " << (i + 1)
                     << " (arrival time " << arrivalTime
                     << " >= simulation time " << simulationTime << ")" << endl;
                break;
            }

            Customer* customer = new Customer(arrivalTime);
            allCustomers.push_back(customer);
            FEL.push(Event(Event::ARRIVAL, arrivalTime, customer));
            totalCustomersArrived++;
        }

        cout << "Total arrival events created: " << totalCustomersArrived << endl;
        cout << string(70, '=') << endl;
    }

    // Find available server
    Server* findAvailableServer() {
        for (auto server : servers) {
            if (server->isAvailable()) {
                return server;
            }
        }
        return nullptr;
    }

    // Assign customer to server
    void assignCustomerToServer(Customer* customer, Server* server, int currentTime) {
        // Get service time for this customer
        int serviceIndex = customer->id - 1;
        if (serviceIndex >= serviceTimes.size()) {
            serviceIndex = serviceTimes.size() - 1;
        }
        int serviceTime = serviceTimes[serviceIndex];

        customer->assignService(currentTime, serviceTime, server->id);
        server->assignCustomer(customer);

        // Add departure event to FEL
        FEL.push(Event(Event::DEPARTURE, customer->endServiceTime,
                      customer, server->id));
    }

    // Process departures
    void processDepartures(int currentTime, vector<Event>& departuresNow) {
        priority_queue<Event> tempFEL;

        while (!FEL.empty()) {
            Event event = FEL.top();
            FEL.pop();

            if (event.type == Event::DEPARTURE && event.time == currentTime) {
                departuresNow.push_back(event);
            } else {
                tempFEL.push(event);
            }
        }

        FEL = tempFEL;

        // Process each departure
        for (const auto& event : departuresNow) {
            Server* server = servers[event.serverId - 1];
            server->releaseCustomer();
            totalCustomersServed++;
            totalServiceTime += event.customer->serviceTime;
            totalWaitTime += event.customer->waitTime;
            totalSystemTime += (event.time - event.customer->arrivalTime);
        }
    }

    // Process waiting customers
    void processWaitingCustomers(int currentTime) {
        while (!waitingList.empty()) {
            Server* server = findAvailableServer();
            if (server == nullptr) break;

            Customer* customer = waitingList.front();
            waitingList.pop();
            assignCustomerToServer(customer, server, currentTime);
        }
    }

    // Process arrivals
    void processArrivals(int currentTime) {
        priority_queue<Event> tempFEL;
        vector<Customer*> arrivalsNow;

        while (!FEL.empty()) {
            Event event = FEL.top();
            FEL.pop();

            if (event.type == Event::ARRIVAL && event.time == currentTime) {
                arrivalsNow.push_back(event.customer);
            } else {
                tempFEL.push(event);
            }
        }

        FEL = tempFEL;

        // Process each arrival
        for (auto customer : arrivalsNow) {
            Server* server = findAvailableServer();
            if (server != nullptr && waitingList.empty()) {
                assignCustomerToServer(customer, server, currentTime);
            } else {
                waitingList.push(customer);
                maxQueueLength = max(maxQueueLength, (int)waitingList.size());
            }
        }
    }

    // Collect statistics
    void collectStatistics(int currentTime) {
        Statistics stats;
        stats.clock = currentTime;
        stats.customersWaiting = waitingList.size();
        stats.serversIdle = 0;
        stats.serversActive = 0;
        stats.customersInService = 0;

        for (auto server : servers) {
            if (server->isAvailable()) {
                stats.serversIdle++;
                server->idleTime++;
            } else {
                stats.serversActive++;
                stats.customersInService++;
            }
        }

        stats.arrivalsInSystem = stats.customersInService + stats.customersWaiting;
        statisticsTable.push_back(stats);
    }

    // Run simulation
    void run() {
        cout << "\n" << string(80, '=') << endl;
        cout << "STARTING CALL CENTER SIMULATION" << endl;
        cout << string(80, '=') << endl;
        cout << "Configuration:" << endl;
        cout << "  Number of Servers: " << numServers << endl;
        cout << "  Simulation Time: " << simulationTime << " minutes" << endl;
        cout << "  Inter-arrival Time: [" << MIN_INTERARRIVAL_TIME
             << ", " << MAX_INTERARRIVAL_TIME << "] minutes" << endl;
        cout << "  Service Time: [" << MIN_SERVICE_TIME
             << ", " << MAX_SERVICE_TIME << "] minutes" << endl;
        cout << string(80, '=') << endl;

        // Main simulation loop
        for (int clock = 0; clock <= simulationTime; clock++) {
            vector<Event> departuresNow;

            // Step 3a: Check for departures (finishing services)
            processDepartures(clock, departuresNow);

            // Step 3b: Process waiting customers
            processWaitingCustomers(clock);

            // Step 3c: Process new arrivals
            processArrivals(clock);

            // Collect statistics
            collectStatistics(clock);
        }

        cout << "\nSimulation completed!" << endl;
    }

    // Display statistics table
    void displayStatisticsTable(int interval = DISPLAY_INTERVAL) {
        cout << "\n" << string(90, '=') << endl;
        cout << "STATISTICS TABLE (Every " << interval << " minutes)" << endl;
        cout << string(90, '=') << endl;
        cout << left << setw(8) << "Clock"
             << setw(14) << "In System"
             << setw(14) << "In Service"
             << setw(14) << "Waiting"
             << setw(14) << "Idle Srv"
             << setw(14) << "Active Srv" << endl;
        cout << string(90, '-') << endl;

        for (size_t i = 0; i < statisticsTable.size(); i += interval) {
            const auto& stats = statisticsTable[i];
            cout << left << setw(8) << stats.clock
                 << setw(14) << stats.arrivalsInSystem
                 << setw(14) << stats.customersInService
                 << setw(14) << stats.customersWaiting
                 << setw(14) << stats.serversIdle
                 << setw(14) << stats.serversActive << endl;
        }

        // Display last time point if not already displayed
        if ((statisticsTable.size() - 1) % interval != 0) {
            const auto& stats = statisticsTable.back();
            cout << left << setw(8) << stats.clock
                 << setw(14) << stats.arrivalsInSystem
                 << setw(14) << stats.customersInService
                 << setw(14) << stats.customersWaiting
                 << setw(14) << stats.serversIdle
                 << setw(14) << stats.serversActive << endl;
        }
    }

    // Display server status details
    void displayServerStatus() {
        cout << "\n" << string(90, '=') << endl;
        cout << "SERVER STATUS AT END OF SIMULATION" << endl;
        cout << string(90, '=') << endl;

        for (auto server : servers) {
            cout << "\nServer " << server->id << ":" << endl;
            cout << "  Status: " << (server->busy ? "BUSY" : "IDLE") << endl;
            if (server->busy && server->currentCustomer) {
                cout << "  Current Customer: " << server->currentCustomer->id << endl;
                cout << "  Service will end at: " << server->currentCustomer->endServiceTime << endl;
            }
            cout << "  Total Customers Served: " << server->customersServed << endl;
            cout << "  Total Service Time: " << server->totalServiceTime << " minutes" << endl;
            cout << "  Total Idle Time: " << server->idleTime << " minutes" << endl;
            double utilization = (double)server->totalServiceTime / simulationTime * 100.0;
            cout << fixed << setprecision(2);
            cout << "  Utilization: " << utilization << "%" << endl;
        }
    }

    // Display final statistics
    void displayFinalStatistics() {
        cout << "\n" << string(90, '=') << endl;
        cout << "FINAL STATISTICS SUMMARY" << endl;
        cout << string(90, '=') << endl;

        cout << "\nCustomer Statistics:" << endl;
        cout << "  Total Customers Arrived: " << totalCustomersArrived << endl;
        cout << "  Total Customers Served: " << totalCustomersServed << endl;
        cout << "  Customers Still in System: " << (totalCustomersArrived - totalCustomersServed) << endl;
        cout << "  Customers in Queue: " << waitingList.size() << endl;
        cout << "  Maximum Queue Length: " << maxQueueLength << endl;

        if (totalCustomersServed > 0) {
            cout << fixed << setprecision(2);
            cout << "\n  Average Wait Time: " << (totalWaitTime / totalCustomersServed) << " minutes" << endl;
            cout << "  Average Service Time: " << (totalServiceTime / totalCustomersServed) << " minutes" << endl;
            cout << "  Average System Time: " << (totalSystemTime / totalCustomersServed) << " minutes" << endl;
        }

        cout << "\n" << string(90, '-') << endl;
        cout << "Per-Server Statistics:" << endl;
        cout << string(90, '-') << endl;
        cout << left << setw(12) << "Server ID"
             << setw(18) << "Customers Served"
             << setw(18) << "Service Time"
             << setw(18) << "Idle Time"
             << setw(18) << "Utilization %" << endl;
        cout << string(90, '-') << endl;

        int totalServed = 0;
        for (auto server : servers) {
            double utilization = (double)server->totalServiceTime / simulationTime * 100.0;
            cout << left << setw(12) << server->id
                 << setw(18) << server->customersServed
                 << setw(18) << server->totalServiceTime
                 << setw(18) << server->idleTime
                 << fixed << setprecision(2) << setw(18) << utilization << endl;
            totalServed += server->customersServed;
        }

        cout << string(90, '-') << endl;
        double avgUtilization = 0;
        for (auto server : servers) {
            avgUtilization += (double)server->totalServiceTime / simulationTime;
        }
        avgUtilization = (avgUtilization / numServers) * 100.0;

        cout << "Total customers served by all servers: " << totalServed << endl;
        cout << fixed << setprecision(2);
        cout << "Average server utilization: " << avgUtilization << "%" << endl;

        cout << "\n" << string(90, '=') << endl;
    }

    // Display detailed customer information INCLUDING SERVER ID
        void displayCustomerDetails() {
        cout << "\n" << string(110, '=') << endl;
        cout << "DETAILED CUSTOMER INFORMATION" << endl;
        cout << string(110, '=') << endl;
        cout << left << setw(10) << "Cust ID"
             << setw(12) << "Arrival"
             << setw(14) << "Start Service"
             << setw(14) << "End Service"
             << setw(12) << "Wait Time"
             << setw(14) << "Service Time"
             << setw(14) << "System Time"
             << setw(12) << "Server ID" << endl;
        cout << string(110, '-') << endl;

        int servedCount = 0;
        int notServedCount = 0;

        for (auto customer : allCustomers) {
            if (customer->startServiceTime != -1) {
                // Customer was served
                int systemTime = customer->endServiceTime - customer->arrivalTime;
                cout << left << setw(10) << customer->id
                     << setw(12) << customer->arrivalTime
                     << setw(14) << customer->startServiceTime
                     << setw(14) << customer->endServiceTime
                     << setw(12) << customer->waitTime
                     << setw(14) << customer->serviceTime
                     << setw(14) << systemTime
                     << setw(12) << customer->serverId << endl;
                servedCount++;
            } else {
                // Customer still in system (not served yet or in queue)
                cout << left << setw(10) << customer->id
                     << setw(12) << customer->arrivalTime
                     << setw(14) << "N/A"
                     << setw(14) << "N/A"
                     << setw(12) << "N/A"
                     << setw(14) << "N/A"
                     << setw(14) << "N/A"
                     << setw(12) << "Not Served" << endl;
                notServedCount++;
            }
        }

        cout << string(110, '-') << endl;
        cout << "Total customers displayed: " << allCustomers.size() << endl;
        cout << "  Served: " << servedCount << endl;
        cout << "  Not Served: " << notServedCount << endl;
        cout << string(110, '=') << endl;
    }
};

// ==================== Main Function ====================
int main() {
    cout << "========================================" << endl;
    cout << "  CALL CENTER SIMULATION SYSTEM" << endl;
    cout << "========================================" << endl;
    cout << "\nSimulation Configuration:" << endl;
    cout << "  Server Count: " << SERVER_COUNT << endl;
    cout << "  Simulation Time: " << SIMULATION_TIME << " minutes" << endl;
    cout << "  Inter-arrival Time Range: [" << MIN_INTERARRIVAL_TIME
         << ", " << MAX_INTERARRIVAL_TIME << "] minutes" << endl;
    cout << "  Service Time Range: [" << MIN_SERVICE_TIME
         << ", " << MAX_SERVICE_TIME << "] minutes" << endl;
    cout << "========================================" << endl;

    // Create call center
    CallCenter callCenter(SERVER_COUNT, SIMULATION_TIME);

    // Generate probabilistic data
    callCenter.generateInterArrivalTimes();
    callCenter.generateServiceTimes();

    // Initialize and run simulation
    callCenter.initializeFEL();
    callCenter.run();

    // Display results
    callCenter.displayStatisticsTable(DISPLAY_INTERVAL);
    callCenter.displayServerStatus();
    callCenter.displayCustomerDetails();
    callCenter.displayFinalStatistics();

    return 0;
}