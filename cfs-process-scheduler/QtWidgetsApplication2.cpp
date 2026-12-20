// GUI for the CFS Scheduler (Red-Black Tree) project.
// Qt headers FIRST, then cfs_core.h (it has "using namespace std").
#include "QtWidgetsApplication2.h"

#include <QApplication>
#include <QWidget>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QPushButton>
#include <QLabel>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QSlider>
#include <QTimer>
#include <QPlainTextEdit>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#include <QPainter>
#include <QPaintEvent>
#include <QColor>
#include <QFont>
#include <QStringList>

#include <sstream>
#include <iostream>

#include "cfs_core.h"   // your scheduler + RB tree (original code + trace hooks)

namespace {

QColor procColor(int pid) { return QColor::fromHsv((pid * 53) % 360, 110, 240); }

// ---------------------------------------------------------------
// Gantt chart: one coloured block per time slice
// ---------------------------------------------------------------
class GanttWidget : public QWidget {
public:
    explicit GanttWidget(const QString& title, QWidget* parent = nullptr)
        : QWidget(parent), title_(title) { setMinimumHeight(105); }

    void setData(const vector<Seg>& segs) { segs_ = segs; update(); }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), Qt::white);

        QFont bold = font();
        bold.setBold(true);
        p.setFont(bold);
        p.setPen(Qt::black);
        p.drawText(8, 18, title_);
        p.setFont(font());

        if (segs_.empty()) {
            p.setPen(Qt::gray);
            p.drawText(8, 55, "Press \"Run scheduler\" to see the timeline");
            return;
        }

        int total = 1;
        for (const Seg& s : segs_) total = std::max(total, s.end);

        const int L = 10, R = 10, top = 30, h = 40;
        double scale = double(width() - L - R) / total;

        for (const Seg& s : segs_) {
            QRectF r(L + s.start * scale, top, (s.end - s.start) * scale, h);
            p.setPen(QColor(70, 70, 70));
            p.setBrush(procColor(s.pid));
            p.drawRect(r);
            p.save();
            p.setClipRect(r);
            p.setPen(Qt::black);
            p.drawText(r, Qt::AlignCenter, QString::fromStdString(s.name));
            p.restore();
        }

        // time ticks at every slice boundary (skipping ones that would overlap)
        vector<int> ticks;
        for (const Seg& s : segs_) { ticks.push_back(s.start); ticks.push_back(s.end); }
        std::sort(ticks.begin(), ticks.end());
        ticks.erase(std::unique(ticks.begin(), ticks.end()), ticks.end());

        p.setPen(Qt::black);
        double lastX = -100;
        for (int t : ticks) {
            double x = L + t * scale;
            if (x - lastX < 24) continue;
            p.drawLine(QPointF(x, top + h), QPointF(x, top + h + 5));
            p.drawText(QRectF(x - 15, top + h + 6, 30, 16), Qt::AlignCenter, QString::number(t));
            lastX = x;
        }
    }

private:
    QString title_;
    vector<Seg> segs_;
};

// ---------------------------------------------------------------
// Red-black tree drawing: red/black circles, gold ring = leftmost
// ---------------------------------------------------------------
class TreeWidget : public QWidget {
public:
    explicit TreeWidget(QWidget* parent = nullptr) : QWidget(parent) { setMinimumHeight(360); }

    void clear() { has_ = false; update(); }

    void setStep(const vector<VizNode>& nodes, const QString& running, double minVr) {
        nodes_ = nodes;
        running_ = running;
        minVr_ = minVr;
        has_ = true;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), Qt::white);

        if (!has_) {
            p.setPen(Qt::gray);
            p.drawText(rect(), Qt::AlignCenter, "Press \"Run scheduler\", then step through the tree here");
            return;
        }

        p.setPen(Qt::black);
        QString header = running_.isEmpty()
            ? QString("Nothing running (min_vruntime = %1)").arg(minVr_, 0, 'f', 1)
            : QString("Running now: %1 (taken out of the tree)   |   min_vruntime = %2").arg(running_).arg(minVr_, 0, 'f', 1);
        p.drawText(10, 20, header);

        // legend
        p.setPen(Qt::gray);
        p.drawText(10, height() - 10, "red = red node, black = black node, gold ring = leftmost (runs next), vr = vruntime");

        if (nodes_.empty()) {
            p.setPen(Qt::darkGray);
            p.drawText(rect(), Qt::AlignCenter, "(the tree is empty)");
            return;
        }

        int n = (int)nodes_.size();
        int maxDepth = 0;
        for (const VizNode& v : nodes_) maxDepth = std::max(maxDepth, v.depth);

        const double top = 75, bottom = 40, side = 20;
        double xs = (width() - 2 * side) / double(n);
        double ys = maxDepth > 0 ? std::min(85.0, (height() - top - bottom - 20) / maxDepth) : 0.0;
        double r = std::max(9.0, std::min(24.0, xs * 0.45));

        auto pos = [&](const VizNode& v) {
            return QPointF(side + (v.x + 0.5) * xs, top + v.depth * ys);
        };

        // edges first
        p.setPen(QPen(QColor(130, 130, 130), 2));
        for (const VizNode& v : nodes_)
            if (v.parent >= 0) p.drawLine(pos(nodes_[v.parent]), pos(v));

        // nodes
        QFont f = font();
        if (r < 14) f.setPointSize(7);
        for (const VizNode& v : nodes_) {
            QPointF c = pos(v);
            if (v.isMin) {
                p.setPen(QPen(QColor(255, 193, 7), 4));
                p.setBrush(Qt::NoBrush);
                p.drawEllipse(c, r + 4, r + 4);
            }
            p.setPen(Qt::NoPen);
            p.setBrush(v.red ? QColor(200, 40, 40) : QColor(35, 35, 35));
            p.drawEllipse(c, r, r);

            p.setFont(f);
            p.setPen(Qt::white);
            p.drawText(QRectF(c.x() - r, c.y() - r, 2 * r, 2 * r), Qt::AlignCenter, QString::fromStdString(v.name));

            p.setFont(font());
            p.setPen(Qt::black);
            p.drawText(QRectF(c.x() - 40, c.y() + r + 3, 80, 14), Qt::AlignCenter,
                       QString("vr=%1").arg(v.vr, 0, 'f', 1));
            if (v.isMin)
                p.drawText(QRectF(c.x() - 40, c.y() - r - 20, 80, 14), Qt::AlignCenter, "leftmost");
        }
    }

private:
    vector<VizNode> nodes_;
    QString running_;
    double minVr_ = 0;
    bool has_ = false;
};

void setCell(QTableWidget* t, int row, int col, const QString& text, const QColor* bg = nullptr) {
    auto* it = new QTableWidgetItem(text);
    it->setTextAlignment(Qt::AlignCenter);
    it->setFlags(it->flags() & ~Qt::ItemIsEditable);
    if (bg) it->setBackground(*bg);
    t->setItem(row, col, it);
}

} // namespace

// ===============================================================
// Window internals
// ===============================================================
struct QtWidgetsApplication2::Impl {
    QMainWindow* win = nullptr;
    QTabWidget* tabs = nullptr;

    QTableWidget* input = nullptr;
    QDoubleSpinBox* latencySpin = nullptr;
    QSpinBox* minGranSpin = nullptr;
    QSpinBox* quantumSpin = nullptr;

    GanttWidget* cfsGantt = nullptr;
    GanttWidget* rrGantt = nullptr;
    QTableWidget* results = nullptr;
    QTableWidget* compare = nullptr;

    TreeWidget* treeView = nullptr;
    QSlider* slider = nullptr;
    QLabel* stepLabel = nullptr;
    QPushButton* playBtn = nullptr;
    QTimer* timer = nullptr;

    QPlainTextEdit* testOut = nullptr;

    Trace trace;

    void build(QMainWindow* w);
    void addRow(const QString& name, int arrival, int burst, int nice);
    void loadDemo();
    void loadFile();
    bool readProcesses(vector<Process>& ps);
    void run();
    void showStep(int i);
    void runSelfTest();
};

void QtWidgetsApplication2::Impl::addRow(const QString& name, int arrival, int burst, int nice) {
    int r = input->rowCount();
    input->insertRow(r);
    input->setItem(r, 0, new QTableWidgetItem(name));
    input->setItem(r, 1, new QTableWidgetItem(QString::number(arrival)));
    input->setItem(r, 2, new QTableWidgetItem(QString::number(burst)));
    input->setItem(r, 3, new QTableWidgetItem(QString::number(nice)));
}

void QtWidgetsApplication2::Impl::loadDemo() {
    input->setRowCount(0);
    addRow("P1", 0, 24, 0);
    addRow("P2", 0, 10, -5);
    addRow("P3", 2, 16, 5);
    addRow("P4", 4, 8, 0);
    addRow("P5", 6, 30, 10);
    addRow("P6", 8, 12, -10);
}

void QtWidgetsApplication2::Impl::loadFile() {
    QString path = QFileDialog::getOpenFileName(win, "Open workload file", QString(),
                                                "Text files (*.txt);;All files (*)");
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(win, "Cannot open file", "Could not open " + path);
        return;
    }
    QTextStream in(&f);
    QString text = in.readAll();
    QStringList parts = text.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    if (parts.size() < 4) {
        QMessageBox::warning(win, "Empty file", "Each line should be:  name arrival burst nice");
        return;
    }
    input->setRowCount(0);
    for (int i = 0; i + 3 < parts.size(); i += 4)
        addRow(parts[i], parts[i + 1].toInt(), parts[i + 2].toInt(), parts[i + 3].toInt());
}

bool QtWidgetsApplication2::Impl::readProcesses(vector<Process>& ps) {
    ps.clear();
    for (int r = 0; r < input->rowCount(); r++) {
        auto cell = [&](int c) {
            QTableWidgetItem* it = input->item(r, c);
            return it ? it->text().trimmed() : QString();
        };
        bool ok1 = false, ok2 = false, ok3 = false;
        QString name = cell(0);
        int a = cell(1).toInt(&ok1);
        int b = cell(2).toInt(&ok2);
        int nc = cell(3).toInt(&ok3);
        if (name.isEmpty() || !ok1 || !ok2 || !ok3 || a < 0 || b <= 0) {
            QMessageBox::warning(win, QString("Check row %1").arg(r + 1),
                                 "Name can't be empty, arrival must be 0 or more, burst must be more than 0, "
                                 "and nice must be a whole number (-20 to 19).");
            return false;
        }
        Process p;
        p.pid = (int)ps.size() + 1;
        p.name = name.toStdString();
        p.arrival = a;
        p.burst = p.remaining = b;
        p.nice = nc;
        p.weight = PRIO_TO_WEIGHT[std::max(-20, std::min(19, nc)) + 20];
        ps.push_back(p);
    }
    if (ps.empty()) {
        QMessageBox::information(win, "No processes", "Add at least one process first.");
        return false;
    }
    return true;
}

void QtWidgetsApplication2::Impl::run() {
    vector<Process> ps;
    if (!readProcesses(ps)) return;

    timer->stop();
    playBtn->setText("Play");

    vector<Process> cfsPs = ps, rrPs = ps;
    trace = Trace();
    Metrics cfs = runCFS(cfsPs, false, latencySpin->value(), minGranSpin->value(), &trace);
    vector<Seg> rrSegs;
    Metrics rr = runRR(rrPs, quantumSpin->value(), &rrSegs);

    cfsGantt->setData(trace.gantt);
    rrGantt->setData(rrSegs);

    // per-process table (CFS)
    results->setRowCount((int)cfsPs.size());
    for (int i = 0; i < (int)cfsPs.size(); i++) {
        const Process& p = cfsPs[i];
        int turn = p.finish - p.arrival;
        QColor c = procColor(p.pid);
        setCell(results, i, 0, QString::fromStdString(p.name), &c);
        setCell(results, i, 1, QString::number(p.arrival));
        setCell(results, i, 2, QString::number(p.burst));
        setCell(results, i, 3, QString::number(p.nice));
        setCell(results, i, 4, QString::number(p.weight));
        setCell(results, i, 5, QString::number(p.finish));
        setCell(results, i, 6, QString::number(turn - p.burst));
        setCell(results, i, 7, QString::number(turn));
        setCell(results, i, 8, QString::number(p.firstRun - p.arrival));
    }

    // comparison table
    auto fillMetrics = [&](int row, const QString& name, const Metrics& m) {
        setCell(compare, row, 0, name);
        setCell(compare, row, 1, QString::number(m.avgWait, 'f', 2));
        setCell(compare, row, 2, QString::number(m.avgTurn, 'f', 2));
        setCell(compare, row, 3, QString::number(m.avgResp, 'f', 2));
        setCell(compare, row, 4, QString::number(m.ctxSwitches));
        setCell(compare, row, 5, QString::number(m.makespan));
    };
    fillMetrics(0, "CFS (RB tree)", cfs);
    fillMetrics(1, QString("Round Robin (q=%1)").arg(quantumSpin->value()), rr);

    // tree viewer
    int steps = (int)trace.steps.size();
    slider->setRange(0, std::max(0, steps - 1));
    slider->setValue(0);
    showStep(0);
}

void QtWidgetsApplication2::Impl::showStep(int i) {
    if (i < 0 || i >= (int)trace.steps.size()) return;
    const Step& s = trace.steps[i];
    treeView->setStep(s.nodes, QString::fromStdString(s.running), s.minVr);
    stepLabel->setText(QString("Step %1 of %2   |   t = %3 ms   |   nodes in tree: %4\n%5")
                           .arg(i + 1)
                           .arg((int)trace.steps.size())
                           .arg(s.time)
                           .arg((int)s.nodes.size())
                           .arg(QString::fromStdString(s.text)));
}

void QtWidgetsApplication2::Impl::runSelfTest() {
    testOut->setPlainText("Running... this can take a few seconds in Debug mode.");
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QApplication::processEvents();

    std::ostringstream oss;
    std::streambuf* old = std::cout.rdbuf(oss.rdbuf());   // capture the cout text from selfTest()
    selfTest();
    std::cout.rdbuf(old);

    QApplication::restoreOverrideCursor();
    testOut->setPlainText(QString::fromStdString(oss.str()));
}

void QtWidgetsApplication2::Impl::build(QMainWindow* w) {
    win = w;
    auto* central = new QWidget(w);
    w->setCentralWidget(central);
    auto* rootLay = new QHBoxLayout(central);

    // ======================= LEFT: input =======================
    auto* leftCol = new QVBoxLayout;

    auto* procBox = new QGroupBox("Processes (edit the cells directly)", central);
    auto* procLay = new QVBoxLayout(procBox);
    input = new QTableWidget(0, 4, procBox);
    input->setHorizontalHeaderLabels(QStringList{"Name", "Arrival", "Burst", "Nice"});
    input->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    procLay->addWidget(input);

    auto* btnRow = new QHBoxLayout;
    auto* addBtn = new QPushButton("Add", procBox);
    auto* removeBtn = new QPushButton("Remove", procBox);
    auto* demoBtn = new QPushButton("Demo", procBox);
    auto* fileBtn = new QPushButton("Load file", procBox);
    btnRow->addWidget(addBtn);
    btnRow->addWidget(removeBtn);
    btnRow->addWidget(demoBtn);
    btnRow->addWidget(fileBtn);
    procLay->addLayout(btnRow);
    leftCol->addWidget(procBox, 1);

    auto* setBox = new QGroupBox("Settings", central);
    auto* form = new QFormLayout(setBox);
    latencySpin = new QDoubleSpinBox(setBox);
    latencySpin->setRange(1, 1000);
    latencySpin->setValue(20);
    minGranSpin = new QSpinBox(setBox);
    minGranSpin->setRange(1, 100);
    minGranSpin->setValue(4);
    quantumSpin = new QSpinBox(setBox);
    quantumSpin->setRange(1, 100);
    quantumSpin->setValue(4);
    form->addRow("CFS latency (ms)", latencySpin);
    form->addRow("CFS min granularity (ms)", minGranSpin);
    form->addRow("Round Robin quantum (ms)", quantumSpin);
    leftCol->addWidget(setBox);

    auto* runBtn = new QPushButton("Run scheduler", central);
    runBtn->setMinimumHeight(42);
    QFont rf = runBtn->font();
    rf.setBold(true);
    rf.setPointSize(rf.pointSize() + 2);
    runBtn->setFont(rf);
    leftCol->addWidget(runBtn);

    auto* leftWrap = new QWidget(central);
    leftWrap->setLayout(leftCol);
    leftWrap->setMaximumWidth(380);
    leftWrap->setMinimumWidth(300);
    rootLay->addWidget(leftWrap);

    // ======================= RIGHT: tabs =======================
    tabs = new QTabWidget(central);
    rootLay->addWidget(tabs, 1);

    // ---- tab 1: timeline + results ----
    auto* tab1 = new QWidget;
    auto* t1 = new QVBoxLayout(tab1);
    cfsGantt = new GanttWidget("CFS timeline (Gantt chart)", tab1);
    rrGantt = new GanttWidget("Round Robin timeline (baseline)", tab1);
    t1->addWidget(cfsGantt);
    t1->addWidget(rrGantt);

    t1->addWidget(new QLabel("<b>CFS per-process results</b>", tab1));
    results = new QTableWidget(0, 9, tab1);
    results->setHorizontalHeaderLabels(QStringList{"Name", "Arrival", "Burst", "Nice", "Weight", "Finish",
                                                   "Wait", "Turnaround", "Response"});
    results->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    results->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t1->addWidget(results, 1);

    t1->addWidget(new QLabel("<b>Comparison (same workload)</b>", tab1));
    compare = new QTableWidget(2, 6, tab1);
    compare->setHorizontalHeaderLabels(QStringList{"Scheduler", "Avg wait", "Avg turnaround", "Avg response",
                                                   "Context switches", "Makespan"});
    compare->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    compare->setEditTriggers(QAbstractItemView::NoEditTriggers);
    compare->setMaximumHeight(95);
    t1->addWidget(compare);
    tabs->addTab(tab1, "Timeline and results");

    // ---- tab 2: RB tree step by step ----
    auto* tab2 = new QWidget;
    auto* t2 = new QVBoxLayout(tab2);
    treeView = new TreeWidget(tab2);
    t2->addWidget(treeView, 1);

    stepLabel = new QLabel("Run the scheduler to see the tree.", tab2);
    stepLabel->setWordWrap(true);
    stepLabel->setMinimumHeight(48);
    t2->addWidget(stepLabel);

    auto* ctrl = new QHBoxLayout;
    auto* prevBtn = new QPushButton("< Prev", tab2);
    auto* nextBtn = new QPushButton("Next >", tab2);
    playBtn = new QPushButton("Play", tab2);
    slider = new QSlider(Qt::Horizontal, tab2);
    slider->setRange(0, 0);
    ctrl->addWidget(prevBtn);
    ctrl->addWidget(playBtn);
    ctrl->addWidget(nextBtn);
    ctrl->addWidget(slider, 1);
    t2->addLayout(ctrl);
    tabs->addTab(tab2, "RB tree step by step");

    // ---- tab 3: stress test ----
    auto* tab3 = new QWidget;
    auto* t3 = new QVBoxLayout(tab3);
    auto* info = new QLabel("Builds big random red-black trees (1500 inserts, 750 random deletes, full drain) and "
                            "checks every red-black rule, the BST order and the cached leftmost after every single "
                            "operation.", tab3);
    info->setWordWrap(true);
    t3->addWidget(info);
    auto* testBtn = new QPushButton("Run RB tree stress test", tab3);
    testBtn->setMinimumHeight(36);
    t3->addWidget(testBtn);
    testOut = new QPlainTextEdit(tab3);
    testOut->setReadOnly(true);
    t3->addWidget(testOut, 1);
    tabs->addTab(tab3, "Stress test");

    timer = new QTimer(w);
    timer->setInterval(900);

    // ======================= connections =======================
    QObject::connect(addBtn, &QPushButton::clicked, w, [this]() {
        addRow("P" + QString::number(input->rowCount() + 1), 0, 10, 0);
    });
    QObject::connect(removeBtn, &QPushButton::clicked, w, [this]() {
        int r = input->currentRow();
        if (r >= 0) input->removeRow(r);
    });
    QObject::connect(demoBtn, &QPushButton::clicked, w, [this]() { loadDemo(); });
    QObject::connect(fileBtn, &QPushButton::clicked, w, [this]() { loadFile(); });
    QObject::connect(runBtn, &QPushButton::clicked, w, [this]() { run(); });
    QObject::connect(testBtn, &QPushButton::clicked, w, [this]() { runSelfTest(); });

    QObject::connect(slider, &QSlider::valueChanged, w, [this](int v) { showStep(v); });
    QObject::connect(prevBtn, &QPushButton::clicked, w, [this]() { slider->setValue(slider->value() - 1); });
    QObject::connect(nextBtn, &QPushButton::clicked, w, [this]() { slider->setValue(slider->value() + 1); });
    QObject::connect(playBtn, &QPushButton::clicked, w, [this]() {
        if (timer->isActive()) {
            timer->stop();
            playBtn->setText("Play");
        } else {
            if (slider->value() >= slider->maximum()) slider->setValue(0);
            timer->start();
            playBtn->setText("Pause");
        }
    });
    QObject::connect(timer, &QTimer::timeout, w, [this]() {
        if (slider->value() < slider->maximum()) {
            slider->setValue(slider->value() + 1);
        } else {
            timer->stop();
            playBtn->setText("Play");
        }
    });

    loadDemo();
    run();   // show the demo results and tree right when the app opens
}

// ===============================================================
QtWidgetsApplication2::QtWidgetsApplication2(QWidget *parent)
    : QMainWindow(parent), d(new Impl)
{
    setWindowTitle("CFS Scheduler - Red-Black Tree Visualizer");
    resize(1300, 800);
    d->build(this);
}

QtWidgetsApplication2::~QtWidgetsApplication2()
{
    delete d;
}
