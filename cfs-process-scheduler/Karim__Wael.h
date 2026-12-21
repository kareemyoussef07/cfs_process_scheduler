// OWNER: Karim Wael
// CFS scheduler (Process, PRIO_TO_WEIGHT, runCFS)
// Included twice by cfs_core.h: first for Process / weights, later for runCFS.

#ifndef KARIM_WAEL_TYPES
#define KARIM_WAEL_TYPES

// ---------------------------------------------------------------
// OWNER: Karim Wael (CFS scheduler)
// Be ready to explain: nice -> weight, and why nice 0 = 1024
// ---------------------------------------------------------------
// Linux prio_to_weight table, index = nice + 20 (nice 0 -> 1024)
static const int PRIO_TO_WEIGHT[40] = {
    88761, 71755, 56483, 46273, 36291, 29154, 23254, 18705, 14949, 11916,
    9548,  7620,  6100,  4904,  3906,  3121,  2501,  1991,  1586,  1277,
    1024,  820,   655,   526,   423,   335,   272,   215,   172,   137,
    110,   87,    70,    56,    45,    36,    29,    23,    18,    15};
static const int NICE0 = 1024;

struct Process {
    int pid;
    string name;
    int arrival, burst, remaining, nice, weight;
    double vruntime = 0;
    int firstRun = -1, finish = 0;
};

#endif

#ifdef KARIM_WAEL_INCLUDE_SCHEDULER
#ifndef KARIM_WAEL_RUNCFS
#define KARIM_WAEL_RUNCFS

// ======================= CFS SCHEDULER =======================
// ---------------------------------------------------------------
// OWNER: Karim Wael (scheduler loop)
// Be ready to explain: vruntime, the slice formula, min_vruntime,
// and the first 3 trace lines with real numbers
// Data flow: arrives -> insert by vruntime -> leftmost runs ->
//            vruntime grows -> reinserted or finished
// ---------------------------------------------------------------
inline Metrics runCFS(vector<Process>& ps, bool verbose, double latency = 20, int minGran = 4, Trace* tr = nullptr) {
    sort(ps.begin(), ps.end(), [](auto& a, auto& b) { return a.arrival < b.arrival; });
    RBTree tree;
    int n = ps.size(), next = 0, done = 0, time = 0, cs = 0, lastPid = -1;
    long long totalWeight = 0;
    double minVruntime = 0;
    string gantt;

    while (done < n) {
        // admit arrivals; new tasks start at min_vruntime so they don't starve others
        while (next < n && ps[next].arrival <= time) {
            Process& p = ps[next++];
            p.vruntime = max(p.vruntime, minVruntime);
            tree.insert(&p);
            totalWeight += p.weight;
            if (verbose) cout << "[t=" << time << "] " << p.name << " arrives (vr=" << p.vruntime << ")\n";
            if (tr) snap(tr, time, p.name + " arrives and is inserted with vruntime " + f1(p.vruntime), tree, "", minVruntime);
        }
        if (tree.empty()) {  // CPU idle: jump to next arrival
            time = ps[next].arrival;
            continue;
        }
        Process* cur = tree.extractMin();
        minVruntime = max(minVruntime, cur->vruntime);
        if (cur->firstRun < 0) cur->firstRun = time;
        if (lastPid != cur->pid) { cs++; lastPid = cur->pid; }

        int slice = max(minGran, (int)(latency * cur->weight / totalWeight));
        int run = min(slice, cur->remaining);
        if (tr) snap(tr, time, "Leftmost node " + cur->name + " (smallest vruntime " + f1(cur->vruntime) + ") is removed from the tree and runs for " + to_string(run) + " ms (slice " + to_string(slice) + ")", tree, cur->name, minVruntime);
        if (verbose)
            cout << "[t=" << setw(3) << time << "] run " << cur->name << " for " << run << "ms (slice=" << slice
                 << ", vr " << fixed << setprecision(1) << cur->vruntime << " -> "
                 << cur->vruntime + run * (double)NICE0 / cur->weight << ")\n";
        gantt += "|" + cur->name + ":" + to_string(time) + "-" + to_string(time + run);
        if (tr) tr->gantt.push_back({cur->name, cur->pid, time, time + run});
        time += run;
        cur->remaining -= run;
        cur->vruntime += run * (double)NICE0 / cur->weight;

        if (cur->remaining > 0) {
            tree.insert(cur);
            if (tr) snap(tr, time, cur->name + " ran, its vruntime grew to " + f1(cur->vruntime) + " and it goes back into the tree (" + to_string(cur->remaining) + " ms left)", tree, "", minVruntime);
        } else {
            cur->finish = time;
            totalWeight -= cur->weight;
            done++;
            if (verbose) cout << "        " << cur->name << " finished at t=" << time << "\n";
            if (tr) snap(tr, time, cur->name + " finished at t=" + to_string(time) + " and is not reinserted", tree, "", minVruntime);
        }
    }
    if (verbose) cout << "\nGantt: " << gantt << "|\n";
    return computeMetrics(ps, cs);
}

#endif
#endif
