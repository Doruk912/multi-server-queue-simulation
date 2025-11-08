## Example Output

```text
========================================
  CALL CENTER SIMULATION SYSTEM
========================================

Simulation Configuration:

  Server Count: 2
  Simulation Time: 100 minutes
  Inter-arrival Time Range: [1, 5] minutes
  Service Time Range: [2, 8] minutes
========================================

======================================================================
INTER-ARRIVAL TIMES GENERATION
======================================================================
Distribution: UNIFORM [1, 5] minutes
----------------------------------------------------------------------
Customer ID    Inter-arrival       Cumulative Time     
----------------------------------------------------------------------
1              2 min               2 min               
2              1 min               3 min               
3              3 min               6 min               
4              1 min               7 min               
5              5 min               12 min              
...
35             2 min               99 min              
36             2 min               101 min             
----------------------------------------------------------------------
Total customers to arrive: 36
======================================================================

==================================================
SERVICE TIMES GENERATION
==================================================
Distribution: UNIFORM [2, 8] minutes
--------------------------------------------------
Customer ID         Service Time             
--------------------------------------------------
1                   8 minutes                
2                   7 minutes                
3                   2 minutes                
...
35                  5 minutes                
36                  7 minutes                
--------------------------------------------------
Total service times generated: 36
==================================================

======================================================================
INITIALIZING FUTURE EVENT LIST (FEL)
======================================================================
Stopping at customer 36 (arrival time 101 >= simulation time 100)
Total arrival events created: 35
======================================================================

================================================================================
STARTING CALL CENTER SIMULATION
================================================================================
Configuration:
  Number of Servers: 2
  Simulation Time: 100 minutes
  Inter-arrival Time: [1, 5] minutes
  Service Time: [2, 8] minutes
================================================================================
Simulation completed!
==========================================================================================

STATISTICS TABLE (Every 10 minutes)
==========================================================================================
Clock   In System     In Service    Waiting       Idle Srv      Active Srv    
------------------------------------------------------------------------------------------
0       0             0             0             2             0             
10      2             2             0             0             2             
20      3             2             1             0             2             
...
100     2             2             0             0             2             
==========================================================================================

SERVER STATUS AT END OF SIMULATION
==========================================================================================
Server 1:
  Status: BUSY
  Current Customer: 33
  Service will end at: 102
  Total Customers Served: 17
  Total Service Time: 86 minutes
  Total Idle Time: 10 minutes
  Utilization: 86.00%

Server 2:
  Status: BUSY
  Current Customer: 35
  Service will end at: 105
  Total Customers Served: 16
  Total Service Time: 76 minutes
  Total Idle Time: 24 minutes
  Utilization: 76.00%

==============================================================================================================
DETAILED CUSTOMER INFORMATION
==============================================================================================================
Cust ID   Arrival     Start Service End Service   Wait Time   Service Time  System Time   Server ID   
--------------------------------------------------------------------------------------------------------------
1         2           2             10            0           8             8             1           
2         3           3             10            0           7             7             2           
3         6           10            12            4           2             6             1           
...
35        99          100           105           1           5             6             2           
--------------------------------------------------------------------------------------------------------------
Total customers displayed: 35
  Served: 35
  Not Served: 0
==============================================================================================================

==========================================================================================
FINAL STATISTICS SUMMARY
==========================================================================================
Customer Statistics:
  Total Customers Arrived: 35
  Total Customers Served: 33
  Customers Still in System: 2
  Customers in Queue: 0
  Maximum Queue Length: 2
  Average Wait Time: 0.64 minutes
  Average Service Time: 4.91 minutes
  Average System Time: 5 minutes
------------------------------------------------------------------------------------------
Per-Server Statistics:
------------------------------------------------------------------------------------------
Server ID   Customers Served  Service Time      Idle Time         Utilization %     
------------------------------------------------------------------------------------------
1           17                86                10                86.00             
2           16                76                24                76.00             
------------------------------------------------------------------------------------------
Total customers served by all servers: 33
Average server utilization: 81.00%
==========================================================================================
