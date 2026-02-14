#include "mainwindow.h"
#include "./ui_mainwindow.h"


static int g_prev[MAX_V];//最短路径前驱

void CreateDN(MGraph *G)
{
    if (!G) return;
    G->vexnum = 0;
    G->arcnum = 0;

    for (int i = 0; i < MAX_V; ++i) {
        G->vexs[i].used = false;
        G->vexs[i].x = 0;
        G->vexs[i].y = 0;
        G->vexs[i].name = "";
        G->vexs[i].intro = "";
    }

    for (int i = 0; i < MAX_V; ++i) {
        for (int j = 0; j < MAX_V; ++j) {
            G->arcs[i][j] = (i == j) ? 0 : INF;
        }
    }
}


void ShortPath(MGraph G, int v0, int p[MAX_V][MAX_V], int d[])
{
    int n = G.vexnum;
    int finalArr[MAX_V];

    for (int v = 0; v < n; ++v) {
        finalArr[v] = 0;
        d[v] = G.arcs[v0][v];
        g_prev[v] = (d[v] < INF && v != v0) ? v0 : -1;
    }
    d[v0] = 0;
    finalArr[v0] = 1;
    g_prev[v0] = -1;

    for (int i = 1; i < n; ++i) {
        int minD = INF;
        int k = -1;
        for (int v = 0; v < n; ++v) {
            if (!finalArr[v] && d[v] < minD) {
                minD = d[v];
                k = v;
            }
        }
        if (k == -1) break;

        finalArr[k] = 1;

        for (int w = 0; w < n; ++w) {
            if (!finalArr[w] && G.arcs[k][w] < INF && d[k] < INF) {
                int nd = d[k] + G.arcs[k][w];
                if (nd < d[w]) {
                    d[w] = nd;
                    g_prev[w] = k;
                }
            }
        }
    }

    // 标记路径节点
    for (int v = 0; v < n; ++v) {
        for (int w = 0; w < n; ++w) p[v][w] = 0;

        int cur = v;
        while (cur != -1) {
            p[v][cur] = 1;
            cur = g_prev[cur];
        }
    }
}


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    ui(new Ui::MainWindow),
    m_scene(nullptr),
    m_edgeCount(0),
    m_lastRedCount(0),
    m_lastSingleRedEdge(-1),
    m_margin(40),
    m_cell(80)
{
    ui->setupUi(this);

    // 初始化图、哈希、边表
    CreateDN(&m_graph);
    hashInit();
    for (int i = 0; i < MAX_E; ++i) {
        m_edges[i].used = false;
        m_edges[i].u = m_edges[i].v = -1;
        m_edges[i].w = 0;
        m_edges[i].line = nullptr;
        m_edges[i].text = nullptr;
    }

    initSceneAndGrid();

    ui->label_5->setWordWrap(true);

    // 绑定按钮
    connect(ui->pushButton,   &QPushButton::clicked, this, &MainWindow::onAddPlaceClicked);
    connect(ui->pushButton_2, &QPushButton::clicked, this, &MainWindow::onConnectPlaceClicked);
    connect(ui->pushButton_3, &QPushButton::clicked, this, &MainWindow::onShortestPathClicked);
}

MainWindow::~MainWindow()
{
    delete ui;
}

//画布
void MainWindow::initSceneAndGrid()
{
    m_scene = new QGraphicsScene(this);
    ui->graphicsView->setScene(m_scene);
    ui->graphicsView->setRenderHint(QPainter::Antialiasing, true);

    //画布边距
    int width  = m_margin * 2 + (GRID_N - 1) * m_cell + 60;
    int height = m_margin * 2 + (GRID_N - 1) * m_cell + 60;
    m_scene->setSceneRect(0, 0, width, height);

    // 画网格线
    QPen gridPen(QColor(160, 160, 160));
    gridPen.setWidth(1);

    int left = m_margin;
    int top  = m_margin;
    int right = m_margin + (GRID_N - 1) * m_cell;
    int bottom = m_margin + (GRID_N - 1) * m_cell;

    for (int i = 0; i < GRID_N; ++i) {
        int x = left + i * m_cell;
        m_scene->addLine(x, top, x, bottom, gridPen);

        int y = top + i * m_cell;
        m_scene->addLine(left, y, right, y, gridPen);
    }

    //坐标标注
    for (int i = 0; i < GRID_N; ++i) {
        // x label
        {
            QGraphicsTextItem* t = m_scene->addText(QString::number(i));
            QPointF p = coordToScene(i, 0);
            t->setPos(p.x() - 5, bottom + 10);
        }
        // y label
        {
            QGraphicsTextItem* t = m_scene->addText(QString::number(i));
            QPointF p = coordToScene(0, i);
            t->setPos(left - 25, p.y() - 10);
        }
    }
}

QPointF MainWindow::coordToScene(int x, int y) const
{
    int sx = m_margin + x * m_cell;
    int sy = m_margin + (GRID_N - 1 - y) * m_cell;
    return QPointF(sx, sy);
}

//线性探测
void MainWindow::hashInit()
{
    for (int i = 0; i < MAX_HASH; ++i) {
        m_hash[i].used = false;
        m_hash[i].key = "";
        m_hash[i].index = -1;
    }
}

unsigned int MainWindow::hashString(const QString& s) const
{
    //h = h*131 + unicode
    unsigned int h = 0;
    for (int i = 0; i < s.length(); ++i) {
        h = h * 131u + (unsigned int)s.at(i).unicode();
    }
    return h % (unsigned int)MAX_HASH;
}

int MainWindow::hashFindIndex(const QString& name) const
{
    if (name.isEmpty()) return -1;
    unsigned int h = hashString(name);

    for (int i = 0; i < MAX_HASH; ++i) {
        int idx = (int)((h + (unsigned int)i) % (unsigned int)MAX_HASH);
        if (!m_hash[idx].used) {
            return -1; // 探测到空位即可判定不存在
        }
        if (m_hash[idx].key == name) {
            return m_hash[idx].index;
        }
    }
    return -1;
}

bool MainWindow::hashInsert(const QString& name, int index)
{
    if (name.isEmpty()) return false;
    unsigned int h = hashString(name);

    for (int i = 0; i < MAX_HASH; ++i) {
        int idx = (int)((h + (unsigned int)i) % (unsigned int)MAX_HASH);
        if (!m_hash[idx].used) {
            m_hash[idx].used = true;
            m_hash[idx].key = name;
            m_hash[idx].index = index;
            return true;
        }
        if (m_hash[idx].key == name) {
            // 已存在则覆盖 index（防止重复插入）
            m_hash[idx].index = index;
            return true;
        }
    }
    return false;
}

//添加地点
bool MainWindow::addPlaceToGraph(int x, int y, const QString& name, const QString& intro, QString& err)
{
    if (x < 0 || x >= GRID_N || y < 0 || y >= GRID_N) {
        err = "坐标必须在 0~4 之间。";
        return false;
    }
    if (name.trimmed().isEmpty()) {
        err = "地点名称不能为空。";
        return false;
    }
    if (m_graph.vexnum >= MAX_V) {
        err = "地点数量已达到上限（25）。";
        return false;
    }
    if (hashFindIndex(name) != -1) {
        err = "地点名称已存在，请更换名称。";
        return false;
    }
    //保证坐标的唯一性
    for (int i = 0; i < m_graph.vexnum; ++i) {
        if (m_graph.vexs[i].used && m_graph.vexs[i].x == x && m_graph.vexs[i].y == y) {
            err = "该坐标已经存在地点，请更换坐标。";
            return false;
        }
    }

    int idx = m_graph.vexnum;
    m_graph.vexs[idx].used = true;
    m_graph.vexs[idx].x = x;
    m_graph.vexs[idx].y = y;
    m_graph.vexs[idx].name = name;
    m_graph.vexs[idx].intro = intro;

    //初始化该点相关的邻接矩阵
    for (int i = 0; i < MAX_V; ++i) {
        m_graph.arcs[idx][i] = (idx == i) ? 0 : INF;
        m_graph.arcs[i][idx] = (idx == i) ? 0 : INF;
    }

    m_graph.vexnum += 1;

    if (!hashInsert(name, idx)) {
        err = "哈希表插入失败（表已满）。";
        return false;
    }

    // 绘制蓝色圆点
    QPointF p = coordToScene(x, y);
    const int r = 10;

    QBrush brush(QColor(173, 216, 230)); // 淡蓝
    QPen noPen(Qt::NoPen);

    QGraphicsEllipseItem* circle = m_scene->addEllipse(p.x() - r, p.y() - r, 2*r, 2*r, noPen, brush);
    circle->setZValue(2);

    QGraphicsTextItem* text = m_scene->addText(name);
    QRectF br = text->boundingRect();
    text->setPos(p.x() - br.width()/2.0, p.y() + r + 2);
    text->setZValue(2);

    return true;
}

//边表
int MainWindow::findEdgeItem(int u, int v) const
{
    for (int i = 0; i < m_edgeCount; ++i) {
        if (!m_edges[i].used) continue;
        if ((m_edges[i].u == u && m_edges[i].v == v) ||
            (m_edges[i].u == v && m_edges[i].v == u)) {
            return i;
        }
    }
    return -1;
}

int MainWindow::createEdgeItem(int u, int v, int w)
{
    if (m_edgeCount >= MAX_E) return -1;

    int idx = m_edgeCount;
    m_edges[idx].used = true;
    m_edges[idx].u = u;
    m_edges[idx].v = v;
    m_edges[idx].w = w;

    // 先创建图元
    QPen pen(QColor(173, 216, 230));
    pen.setWidth(2);

    QPointF p1 = coordToScene(m_graph.vexs[u].x, m_graph.vexs[u].y);
    QPointF p2 = coordToScene(m_graph.vexs[v].x, m_graph.vexs[v].y);

    m_edges[idx].line = m_scene->addLine(QLineF(p1, p2), pen);
    m_edges[idx].line->setZValue(1);

    m_edges[idx].text = m_scene->addText(QString::number(w));
    m_edges[idx].text->setZValue(1);

    updateEdgeGraphics(idx);

    m_edgeCount += 1;
    return idx;
}

void MainWindow::updateEdgeGraphics(int edgeIdx)
{
    if (edgeIdx < 0 || edgeIdx >= m_edgeCount) return;
    if (!m_edges[edgeIdx].used) return;

    int u = m_edges[edgeIdx].u;
    int v = m_edges[edgeIdx].v;

    QPointF p1 = coordToScene(m_graph.vexs[u].x, m_graph.vexs[u].y);
    QPointF p2 = coordToScene(m_graph.vexs[v].x, m_graph.vexs[v].y);

    if (m_edges[edgeIdx].line) {
        m_edges[edgeIdx].line->setLine(QLineF(p1, p2));
    }
    if (m_edges[edgeIdx].text) {
        m_edges[edgeIdx].text->setPlainText(QString::number(m_edges[edgeIdx].w));
        QPointF mid((p1.x() + p2.x()) / 2.0, (p1.y() + p2.y()) / 2.0);
        m_edges[edgeIdx].text->setPos(mid.x() + 5, mid.y() + 5);
    }
}

//更新边
bool MainWindow::addOrUpdateEdge(int u, int v, int w, QString& err)
{
    if (u < 0 || u >= m_graph.vexnum || v < 0 || v >= m_graph.vexnum) {
        err = "地点不存在（请先添加地点）。";
        return false;
    }
    if (u == v) {
        err = "不能连接同一个地点。";
        return false;
    }
    if (w <= 0 || w >= INF) {
        err = "路径长度必须为正整数。";
        return false;
    }

    // 写邻接矩阵
    if (m_graph.arcs[u][v] >= INF) m_graph.arcnum += 1;
    m_graph.arcs[u][v] = w;
    m_graph.arcs[v][u] = w;

    // 边
    int ei = findEdgeItem(u, v);
    if (ei != -1) {
        m_edges[ei].w = w;
        updateEdgeGraphics(ei);
        return true;
    }

    int created = createEdgeItem(u, v, w);
    if (created == -1) {
        err = "边数量超上限，无法继续添加连接。";
        return false;
    }

    return true;
}

// ========= 高亮控制 =========
void MainWindow::setEdgeColor(int edgeIdx, const QColor& c, int width)
{
    if (edgeIdx < 0 || edgeIdx >= m_edgeCount) return;
    if (!m_edges[edgeIdx].used || !m_edges[edgeIdx].line) return;

    QPen pen = m_edges[edgeIdx].line->pen();
    pen.setColor(c);
    pen.setWidth(width);
    m_edges[edgeIdx].line->setPen(pen);
}

void MainWindow::clearRedHighlight()
{

    for (int i = 0; i < m_lastRedCount; ++i) {
        int eidx = m_lastRedEdges[i];
        setEdgeColor(eidx, QColor(173, 216, 230), 2);
    }//把上一次红线恢复淡蓝
    m_lastRedCount = 0;
    m_lastSingleRedEdge = -1;
}

//添加地点
void MainWindow::onAddPlaceClicked()
{
    bool okx = false, oky = false;
    int x = ui->lineEdit->text().toInt(&okx);
    int y = ui->lineEdit_2->text().toInt(&oky);
    QString intro = ui->plainTextEdit->toPlainText().trimmed();
    QString name = ui->lineEdit_3->text().trimmed();

    if (!okx || !oky) {
        QMessageBox::warning(this, "输入错误", "X/Y 必须为整数。");
        return;
    }

    QString err;
    if (!addPlaceToGraph(x, y, name, intro, err)) {
        QMessageBox::warning(this, "添加失败", err);
        return;
    }

    ui->statusbar->showMessage("地点添加成功：" + name, 3000);
}

//连接地点
void MainWindow::onConnectPlaceClicked()
{
    QString n1 = ui->lineEdit_4->text().trimmed();
    QString n2 = ui->lineEdit_5->text().trimmed();
    bool okw = false;
    int w = ui->lineEdit_6->text().toInt(&okw);

    if (n1.isEmpty() || n2.isEmpty()) {
        QMessageBox::warning(this, "输入错误", "地点1/地点2名称不能为空。");
        return;
    }
    if (!okw) {
        QMessageBox::warning(this, "输入错误", "路径长度必须为整数。");
        return;
    }

    int u = hashFindIndex(n1);
    int v = hashFindIndex(n2);
    if (u == -1 || v == -1) {
        QMessageBox::warning(this, "连接失败", "地点名称不存在，请先添加对应地点。");
        return;
    }

    QString err;
    if (!addOrUpdateEdge(u, v, w, err)) {
        QMessageBox::warning(this, "连接失败", err);
        return;
    }

    // 红线重置，再把本次连接高亮为红
    clearRedHighlight();
    int ei = findEdgeItem(u, v);
    if (ei != -1) {
        setEdgeColor(ei, QColor(220, 20, 60), 3); // 红线
        m_lastRedEdges[0] = ei;
        m_lastRedCount = 1;
        m_lastSingleRedEdge = ei;
    }

    ui->statusbar->showMessage("连接成功：" + n1 + " <-> " + n2, 3000);
}

//最短路径高亮
void MainWindow::highlightShortestPath(int s, int t)
{
    int p[MAX_V][MAX_V];
    int d[MAX_V];

    ShortPath(m_graph, s, p, d);

    if (t < 0 || t >= m_graph.vexnum || d[t] >= INF) {
        QMessageBox::warning(this, "无路径", "两点之间不存在可达路径。");
        return;
    }

    // 重置之前的红线（连接高亮/最短路高亮统一重置）
    clearRedHighlight();

    //回溯路径
    int path[MAX_V];
    int cnt = 0;
    int cur = t;
    while (cur != -1 && cnt < MAX_V) {
        path[cnt++] = cur;
        cur = g_prev[cur];
    }

    // 反转得到 s -> t
    for (int i = 0; i < cnt / 2; ++i) {
        int tmp = path[i];
        path[i] = path[cnt - 1 - i];
        path[cnt - 1 - i] = tmp;
    }

    // 逐段高亮边
    int redCount = 0;
    for (int i = 0; i < cnt - 1; ++i) {
        int a = path[i];
        int b = path[i + 1];
        int ei = findEdgeItem(a, b);
        if (ei != -1) {
            setEdgeColor(ei, QColor(220, 20, 60), 3);
            if (redCount < MAX_E) {
                m_lastRedEdges[redCount++] = ei;
            }
        }
    }
    m_lastRedCount = redCount;

    // 终点简介显示
    ui->label_5->setText(m_graph.vexs[t].intro);

    ui->statusbar->showMessage("最短距离 = " + QString::number(d[t]), 5000);
}

//求最短路径
void MainWindow::onShortestPathClicked()
{
    QString sName = ui->lineEdit_7->text().trimmed();
    QString tName = ui->lineEdit_8->text().trimmed();

    if (sName.isEmpty() || tName.isEmpty()) {
        QMessageBox::warning(this, "输入错误", "起始点/目的地名称不能为空。");
        return;
    }

    int s = hashFindIndex(sName);
    int t = hashFindIndex(tName);

    if (s == -1 || t == -1) {
        QMessageBox::warning(this, "求解失败", "起始点或目的地不存在，请先添加地点。");
        return;
    }

    highlightShortestPath(s, t);
}
