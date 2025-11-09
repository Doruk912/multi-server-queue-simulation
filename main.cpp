#include <iostream>
#include <vector>
#include <queue>
#include <random>
#include <iomanip>
#include <algorithm>
#include <numeric>

using namespace std;

// ==================== CONFIGURATION CONSTANTS ====================
const int SERVER_COUNT = 2;             // Number of servers in the call center
const int SIMULATION_TIME = 100;        // Time after which arrivals stop (minutes)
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

    Customer(int arrival)
        : id(nextId++), arrivalTime(arrival), serviceTime(0),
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
    enum Type { DEPARTURE, ARRIVAL };
    Type type;
    int time;
    Customer* customer;
    int serverId;

    Event(Type t, int tm, Customer* c, int sid = -1)
        : type(t), time(tm), customer(c), serverId(sid) {}

    // Priority queue comparator: earliest time first; if equal, DEPARTURE before ARRIVAL
    bool operator<(const Event& other) const {
        if (time == other.time) {
            return type > other.type; // DEPARTURE (0) should be before ARRIVAL (1)
        }
        return time > other.time; // min-heap behavior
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
    int arrivalStopTime; // after this time no new arrivals are scheduled
    vector<Server*> servers;
    priority_queue<Event> FEL; // Future Event List
    queue<Customer*> waitingList;
    vector<Statistics> statisticsTable;
    vector<Customer*> allCustomers;

    // Random/CDF tables
    random_device rd;
    mt19937 gen;
    vector<pair<int,double>> interArrivalTable; // (time, probability)
    vector<pair<int,double>> serviceTable;      // (time, probability)

    // KPI accumulators
    int totalCustomersServed;
    int totalCustomersArrived;
    double totalWaitTime;
    double totalServiceTime;
    int maxQueueLength;
    int totalSystemTime;

    // Additional accumulators for new KPIs
    long long ticks;
    long long queueSum;      // sum over ticks of queue length
    long long systemSum;     // sum over ticks of number in system
    int maxSystemSize;

public:
    CallCenter(int serversCount, int simArrivalsStopTime)
        : numServers(serversCount), arrivalStopTime(simArrivalsStopTime),
          gen(rd()),
          totalCustomersServed(0), totalCustomersArrived(0),
          totalWaitTime(0), totalServiceTime(0), maxQueueLength(0),
          totalSystemTime(0),
          ticks(0), queueSum(0), systemSum(0), maxSystemSize(0) {

        // Initialize servers
        for (int i = 0; i < numServers; i++) {
            this->servers.push_back(new Server(i + 1));
        }

        // Default probability tables (can be adjusted)
        interArrivalTable = {
            {1, 0.10},
            {2, 0.25},
            {3, 0.30},
            {4, 0.20},
            {5, 0.15}
        };

        serviceTable = {
            {2, 0.15},
            {3, 0.20},
            {4, 0.25},
            {5, 0.20},
            {6, 0.15},
            {7, 0.05}
        };
    }

    ~CallCenter() {
        for (auto server : servers) delete server;
        for (auto customer : allCustomers) delete customer;
    }

    // Sample integer value from a (value, probability) table using CDF
    int sampleFromCDF(const vector<pair<int,double>>& table) {
        uniform_real_distribution<double> ur(0.0, 1.0);
        double u = ur(gen);
        double cumulative = 0.0;
        for (const auto& p : table) {
            cumulative += p.second;
            if (u <= cumulative) return p.first;
        }
        return table.back().first;
    }

    // Generate inter-arrival times using the probability table (CDF)
    void generateInterArrivalTimes_CDF_and_initFEL() {
        int currentTime = 0;
        cout << "\n" << string(70, '=') << endl;
        cout << "INTER-ARRIVAL TIMES GENERATION (from CDF)" << endl;
        cout << string(70, '=') << endl;
        cout << left << setw(15) << "Customer ID"
             << setw(20) << "Inter-arrival"
             << setw(20) << "Cumulative Time" << endl;
        cout << string(70, '-') << endl;

        int customerCount = 0;
        while (true) {
            int inter = sampleFromCDF(interArrivalTable);
            currentTime += inter;
            if (currentTime > arrivalStopTime) break;

            Customer* customer = new Customer(currentTime);
            allCustomers.push_back(customer);
            FEL.push(Event(Event::ARRIVAL, currentTime, customer));
            customerCount++;
            totalCustomersArrived++;

            cout << left << setw(15) << customerCount
                 << setw(20) << (to_string(inter) + " min")
                 << setw(20) << (to_string(currentTime) + " min") << endl;
        }

        cout << string(70, '-') << endl;
        cout << "Total arrival events created: " << customerCount << endl;
        cout << string(70, '=') << endl;
    }

    // NEW: Generate and display service times for all customers
    void generateAndDisplayServiceTimes() {
        cout << "\n" << string(70, '=') << endl;
        cout << "SERVICE TIMES GENERATION (from CDF)" << endl;
        cout << string(70, '=') << endl;
        cout << left << setw(15) << "Customer ID"
             << setw(20) << "Arrival Time"
             << setw(20) << "Service Time" << endl;
        cout << string(70, '-') << endl;

        for (auto customer : allCustomers) {
            int sTime = sampleFromCDF(serviceTable);
            customer->serviceTime = sTime;

            cout << left << setw(15) << customer->id
                 << setw(20) << (to_string(customer->arrivalTime) + " min")
                 << setw(20) << (to_string(sTime) + " min") << endl;
        }

        cout << string(70, '-') << endl;
        cout << "Total service times generated: " << allCustomers.size() << endl;
        cout << string(70, '=') << endl;
    }

    // (Optional) Show tables used
    void showProbabilityTables() {
        cout << "\nInter-arrival probability table (value : prob):" << endl;
        for (auto &p : interArrivalTable) cout << "  " << p.first << " : " << p.second << endl;
        cout << "Service time probability table (value : prob):" << endl;
        for (auto &p : serviceTable) cout << "  " << p.first << " : " << p.second << endl;
    }

    // Find available server
    Server* findAvailableServer() {
        for (auto server : servers) {
            if (server->isAvailable()) return server;
        }
        return nullptr;
    }

    // Assign customer to server (serviceTime must already be set in customer)
    void assignCustomerToServer(Customer* customer, Server* server, int currentTime) {
        // customer->serviceTime should be set (we set it before simulation)
        customer->assignService(currentTime, customer->serviceTime, server->id);
        server->assignCustomer(customer);
        // Add departure event to FEL
        FEL.push(Event(Event::DEPARTURE, customer->endServiceTime, customer, server->id));
    }

    // Return true if any server is busy
    bool anyServerBusy() {
        for (auto s : servers) if (s->busy) return true;
        return false;
    }

    // Process departures at currentTime and return how many processed
    vector<Event> processDepartures(int currentTime) {
        vector<Event> departuresNow;
        while (!FEL.empty()) {
            Event ev = FEL.top();
            if (ev.time != currentTime || ev.type != Event::DEPARTURE) break;
            FEL.pop();
            departuresNow.push_back(ev);
        }

        // Actually free servers and update stats
        for (const auto& event : departuresNow) {
            int sid = event.serverId;
            if (sid >= 1 && sid <= (int)servers.size()) {
                Server* server = servers[sid - 1];
                server->releaseCustomer();
            }
            totalCustomersServed++;
            totalServiceTime += event.customer->serviceTime;
            totalWaitTime += event.customer->waitTime;
            totalSystemTime += (event.time - event.customer->arrivalTime);
        }

        return departuresNow;
    }

    // Process waiting customers (assign them to free servers if any)
    int processWaitingCustomers(int currentTime) {
        int assigned = 0;
        while (!waitingList.empty()) {
            Server* server = findAvailableServer();
            if (server == nullptr) break;
            Customer* customer = waitingList.front(); waitingList.pop();
            assignCustomerToServer(customer, server, currentTime);
            assigned++;
        }
        return assigned;
    }

    // Process arrivals at currentTime; service time is already set
    vector<Customer*> processArrivals(int currentTime) {
        vector<Customer*> arrivalsNow;
        while (!FEL.empty()) {
            Event ev = FEL.top();
            if (ev.time != currentTime || ev.type != Event::ARRIVAL) break;
            FEL.pop();
            arrivalsNow.push_back(ev.customer);
        }

        // For each arrival: either assign or enqueue (service time already set)
        for (auto customer : arrivalsNow) {
            Server* server = findAvailableServer();
            if (server != nullptr) {
                assignCustomerToServer(customer, server, currentTime);
            } else {
                waitingList.push(customer);
                maxQueueLength = max(maxQueueLength, (int)waitingList.size());
            }
        }

        return arrivalsNow;
    }

    // Collect statistics for currentTime and update KPI accumulators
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

        // KPI accumulation
        ticks++;
        queueSum += stats.customersWaiting;
        systemSum += stats.arrivalsInSystem;
        maxSystemSize = max(maxSystemSize, stats.arrivalsInSystem);
    }

    // Tick log (concise)
    void logTick(int currentTime, int arrivalsCount, int departuresCount) {
        const Statistics& s = statisticsTable.back();
        cout << "[t=" << setw(3) << currentTime << "] "
             << "Arrivals=" << setw(2) << arrivalsCount << " "
             << "Departures=" << setw(2) << departuresCount << " "
             << "InService=" << setw(2) << s.customersInService << " "
             << "Waiting=" << setw(2) << s.customersWaiting << " "
             << "IdleSrv=" << setw(2) << s.serversIdle << endl;
    }

    // Run simulation
    void run() {
        cout << "\n" << string(80, '=') << endl;
        cout << "STARTING CALL CENTER SIMULATION (CDF-based arrivals & services)" << endl;
        cout << string(80, '=') << endl;
        cout << "Configuration:" << endl;
        cout << "  Number of Servers: " << numServers << endl;
        cout << "  Arrival stop time: " << arrivalStopTime << " minutes" << endl;
        cout << string(80, '=') << endl;

        // Main simulation loop: run while we still have future events, waiting customers or busy servers
        int clock = 0;
        while (!FEL.empty() || !waitingList.empty() || anyServerBusy()) {
            // Advance clock to next event time if no events at current clock and servers idle and waiting empty:
            if (FEL.empty()) {
                // No more arrivals/departures scheduled, but there could be busy servers finishing later.
                // Advance clock by 1 to let servers finish and stats accumulate.
                // (Alternatively we could jump to next departure but we keep it simple tick-by-tick.)
            } else {
                int nextEventTime = FEL.top().time;
                if (nextEventTime > clock && !anyServerBusy() && waitingList.empty()) {
                    // Fast-forward clock to next event to avoid empty ticks
                    clock = nextEventTime;
                }
            }

            // Step A: process departures at this clock
            vector<Event> departures = processDepartures(clock);

            // Step B: assign waiting customers (some servers freed)
            int assignedFromWaitingBefore = processWaitingCustomers(clock);

            // Step C: process arrivals scheduled at this clock
            vector<Customer*> arrivals = processArrivals(clock);

            // Step D: after arrivals, try again to assign waiting (arrivals may have been queued)
            int assignedFromWaitingAfter = processWaitingCustomers(clock);

            // Step E: collect statistics for this tick (after all assignments)
            collectStatistics(clock);

            // Logging for this tick
            logTick(clock, (int)arrivals.size(), (int)departures.size());

            // Advance clock by 1 minute
            clock++;
        }

        cout << "\nSimulation completed! (All events processed and system empty)" << endl;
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
        if (!statisticsTable.empty()) {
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
            double utilization = (double)server->totalServiceTime / max(1, (int)ticks) * 100.0;
            cout << fixed << setprecision(2);
            cout << "  Utilization (of simulated ticks): " << utilization << "%" << endl;
        }
    }

    // Display final statistics including new KPIs
    void displayFinalStatistics() {
        cout << "\n" << string(90, '=') << endl;
        cout << "FINAL STATISTICS SUMMARY" << endl;
        cout << string(90, '=') << endl;

        cout << "\nCustomer Statistics:" << endl;
        cout << "  Total Customers Arrived: " << totalCustomersArrived << endl;
        cout << "  Total Customers Served: " << totalCustomersServed << endl;
        int stillInSystem = totalCustomersArrived - totalCustomersServed;
        cout << "  Customers Still in System: " << stillInSystem << endl;
        cout << "  Customers in Queue: " << waitingList.size() << endl;
        cout << "  Maximum Queue Length: " << maxQueueLength << endl;
        cout << "  Maximum System Size (time-aggregated): " << maxSystemSize << endl;

        if (totalCustomersServed > 0) {
            cout << fixed << setprecision(3);
            cout << "\n  Average Wait Time: " << (totalWaitTime / totalCustomersServed) << " minutes" << endl;
            cout << "  Average Service Time: " << (totalServiceTime / totalCustomersServed) << " minutes" << endl;
            cout << "  Average System Time: " << (totalSystemTime / totalCustomersServed) << " minutes" << endl;
        }

        // New KPIs
        if (ticks > 0) {
            double avgQueueLength = (double)queueSum / (double)ticks;
            double avgNumberInSystem = (double)systemSum / (double)ticks;
            double throughputPerMin = (double)totalCustomersServed / (double)ticks;
            cout << "\nAdditional KPIs (time-averaged over simulated ticks):" << endl;
            cout << fixed << setprecision(4);
            cout << "  Average Queue Length (Lq): " << avgQueueLength << endl;
            cout << "  Average Number in System (L): " << avgNumberInSystem << endl;
            cout << "  Throughput (customers/min): " << throughputPerMin << endl;
            cout << "  Total simulated ticks counted: " << ticks << endl;
        }

        cout << "\n" << string(90, '-') << endl;
        cout << "Per-Server Statistics:" << endl;
        cout << string(90, '-') << endl;
        cout << left << setw(12) << "Server ID"
             << setw(18) << "Customers Served"
             << setw(18) << "Service Time"
             << setw(18) << "Idle Time" << endl;
        cout << string(90, '-') << endl;

        int totalServed = 0;
        for (auto server : servers) {
            cout << left << setw(12) << server->id
                 << setw(18) << server->customersServed
                 << setw(18) << server->totalServiceTime
                 << setw(18) << server->idleTime << endl;
            totalServed += server->customersServed;
        }

        cout << string(90, '-') << endl;
        cout << "Total customers served by all servers: " << totalServed << endl;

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
    cout << "  Arrival stop time: " << SIMULATION_TIME << " minutes" << endl;
    cout << string(40, '-') << endl;

    // Create call center
    CallCenter callCenter(SERVER_COUNT, SIMULATION_TIME);

    // Show probability tables
    callCenter.showProbabilityTables();

    // Generate probabilistic arrivals (CDF) and initialize FEL
    callCenter.generateInterArrivalTimes_CDF_and_initFEL();

    // NEW: Generate and display service times for all customers BEFORE simulation
    callCenter.generateAndDisplayServiceTimes();

    // Run simulation (arrivals have been scheduled up to SIMULATION_TIME; simulation runs until system empty)
    callCenter.run();

    // Display results
    callCenter.displayStatisticsTable(DISPLAY_INTERVAL);
    callCenter.displayServerStatus();
    callCenter.displayCustomerDetails();
    callCenter.displayFinalStatistics();

    return 0;
}