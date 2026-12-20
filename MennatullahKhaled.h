// OWNER: Menna Khaled
// Baseline + metrics (runRR, computeMetrics, printProcTable, printMetrics, main input)
#pragma once

// ======================= METRICS =======================
// ---------------------------------------------------------------
// OWNER: Menna Khaled (baseline + metrics)
// Be ready to explain: wait = turnaround - burst, turnaround =
// finish - arrival, response = first run - arrival
// ---------------------------------------------------------------
struct Metrics {
    double avgWait = 0, avgTurn = 0, avgResp = 0;
    int ctxSwitches = 0;
    int makespan = 0;
};

inline Metrics computeMetrics(const vector<Process>& ps, int cs) {
    Metrics m;
    for (auto& p : ps) {
        int turn = p.finish - p.arrival;
        m.avgTurn += turn;
        m.avgWait += turn - p.burst;
        m.avgResp += p.firstRun - p.arrival;
        m.makespan = max(m.makespan, p.finish);
    }
    int n = ps.size();
    m.avgTurn /= n; m.avgWait /= n; m.avgResp /= n;
    m.ctxSwitches = cs;
    return m;
}

inline void printProcTable(const vector<Process>& ps, const string& title) {
    cout << "\n--- " << title << " ---\n";
    cout << left << setw(6) << "Name" << setw(9) << "Arrival" << setw(7) << "Burst" << setw(6) << "Nice"
         << setw(8) << "Finish" << setw(7) << "Wait" << setw(6) << "Turn" << "Resp\n";
    for (auto& p : ps) {
        int turn = p.finish - p.arrival;
        cout << left << setw(6) << p.name << setw(9) << p.arrival << setw(7) << p.burst << setw(6) << p.nice
             << setw(8) << p.finish << setw(7) << turn - p.burst << setw(6) << turn
             << p.firstRun - p.arrival << "\n";
    }
}

// ======================= ROUND ROBIN (baseline) =======================
// OWNER: Menna Khaled
inline Metrics runRR(vector<Process>& ps, int quantum = 4, vector<Seg>* ganttOut = nullptr) {
    sort(ps.begin(), ps.end(), [](auto& a, auto& b) { return a.arrival < b.arrival; });
    int n = ps.size(), next = 0, done = 0, time = 0, cs = 0, lastPid = -1;
    deque<Process*> q;
    while (done < n) {
        while (next < n && ps[next].arrival <= time) q.push_back(&ps[next++]);
        if (q.empty()) { time = ps[next].arrival; continue; }
        Process* cur = q.front(); q.pop_front();
        if (cur->firstRun < 0) cur->firstRun = time;
        if (lastPid != cur->pid) { cs++; lastPid = cur->pid; }
        int run = min(quantum, cur->remaining);
        if (ganttOut) ganttOut->push_back({cur->name, cur->pid, time, time + run});
        time += run;
        cur->remaining -= run;
        while (next < n && ps[next].arrival <= time) q.push_back(&ps[next++]);
        if (cur->remaining > 0) q.push_back(cur);
        else { cur->finish = time; done++; }
    }
    return computeMetrics(ps, cs);
}

// OWNER: Menna Khaled
inline void printMetrics(const string& name, const Metrics& m) {
    cout << left << setw(14) << name << fixed << setprecision(2) << setw(12) << m.avgWait << setw(12)
         << m.avgTurn << setw(12) << m.avgResp << setw(10) << m.ctxSwitches << m.makespan << "\n";
}
