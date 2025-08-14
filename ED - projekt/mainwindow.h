#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVector>
#include <QPointF>
#include <QFile>
#include <QTextStream>
#include <QPainter>
#include <QMouseEvent>
#include <QInputDialog>
#include <QMessageBox>
#include <algorithm>
#include <cmath>
#include <map>

QT_BEGIN_NAMESPACE
namespace Ui{
    class MainWindow;
}
QT_END_NAMESPACE

struct DataPoint{
    double x;
    double y;
    int category;
    QPointF normalized;
};

struct KNNResult{
    int predictedCategory;
    QVector<QPair<DataPoint, double>> neighbors;
};

class MainWindow : public QMainWindow{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private slots:
    void on_loadButton_clicked();
    void on_kSpinBox_valueChanged(int arg1);
    void on_metricComboBox_currentIndexChanged(int index);
    void on_votingComboBox_currentIndexChanged(int index);

private:
    Ui::MainWindow *ui;
    QVector<DataPoint> trainingData;
    QVector<QPointF> testPoints;
    QVector<int> testCategories;
    QVector<QVector<QPair<DataPoint, double>>> neighborsHistory;
    double minX, maxX, minY, maxY;
    int k;
    bool useEuclidean;
    bool useWeighted;
    bool dataLoaded;

    void loadData(const QString &filename);
    void normalizeData();
    KNNResult classify(const QPointF &point) const;
    double calculateDistance(const QPointF &a, const QPointF &b) const;
    QPointF convertScreenToData(const QPointF &dataPoint, int width, int height, int margin) const;
    QPointF convertDataToScreen(const QPointF &dataPoint, int width, int height, int margin) const;
    QColor getCategoryColor(int category) const;
    void drawAxes(QPainter &painter);
    void drawTrainingData(QPainter &painter);
    void drawTestPoints(QPainter &painter);
    void drawNeighbors(QPainter &painter);
    void updatePlot();
};

#endif // MAINWINDOW_H
