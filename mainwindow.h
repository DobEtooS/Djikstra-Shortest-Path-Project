#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsScene>
#include <QGraphicsLineItem>
#include <QGraphicsTextItem>
#include <QGraphicsEllipseItem>
#include <QMessageBox>
#include <QPen>
#include <QBrush>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

static const int GRID_N  = 5;
static const int MAX_V   = GRID_N * GRID_N;
static const int MAX_E   = 300;
static const int MAX_HASH = 97;
static const int INF     = 1000000000;

// ========= 图与地点信息 =========
struct Place {
    QString name;
    QString intro;
    int x;
    int y;
    bool used;
};

struct MGraph {
    int vexnum;
    int arcnum;
    Place vexs[MAX_V];
    int arcs[MAX_V][MAX_V];//邻接矩阵
};


struct HashEntry {
    bool used;
    QString key;//地点名称
    int index;//对应下标
};

struct EdgeItem {
    bool used;
    int u;
    int v;
    int w;
    QGraphicsLineItem* line;
    QGraphicsTextItem* text;
};


void CreateDN(MGraph * G);
void ShortPath(MGraph G, int v0, int p[MAX_V][MAX_V], int d[]);

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onAddPlaceClicked();
    void onConnectPlaceClicked();
    void onShortestPathClicked();

private:
    Ui::MainWindow *ui;

    QGraphicsScene* m_scene;

    // 图，哈希，边表
    MGraph m_graph;
    HashEntry m_hash[MAX_HASH];
    EdgeItem m_edges[MAX_E];
    int m_edgeCount;

    // 高亮控制
    int m_lastRedEdges[MAX_E];
    int m_lastRedCount;
    int m_lastSingleRedEdge;

    // 绘制参数
    int m_margin;
    int m_cell;

private:
    //绘图与坐标映射
    void initSceneAndGrid();
    QPointF coordToScene(int x, int y) const;

    //哈希表
    void hashInit();
    unsigned int hashString(const QString& s) const;
    int hashFindIndex(const QString& name) const; // 返回顶点下标；找不到返回 -1
    bool hashInsert(const QString& name, int index);

    //图操作
    bool addPlaceToGraph(int x, int y, const QString& name, const QString& intro, QString& err);
    bool addOrUpdateEdge(int u, int v, int w, QString& err);

    //边图元管理
    int findEdgeItem(int u, int v) const;
    int createEdgeItem(int u, int v, int w);
    void updateEdgeGraphics(int edgeIdx);

    //高亮管理
    void clearRedHighlight();
    void setEdgeColor(int edgeIdx, const QColor& c, int width);

    //求最短路并高亮
    void highlightShortestPath(int s, int t);
};

#endif
