#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QFileDialog>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), ui(new Ui::MainWindow), k(3), useEuclidean(true), useWeighted(false), dataLoaded(false){
    ui->setupUi(this);
    setWindowTitle("k-NN Classifier");
    ui->kSpinBox->setValue(3);
    ui->metricComboBox->setCurrentIndex(0);
    ui->votingComboBox->setCurrentIndex(0);
}

MainWindow::~MainWindow(){
    delete ui;
}

void MainWindow::loadData(const QString &filename){
    trainingData.clear();
    QFile file(filename);
    if(!file.open(QIODevice::ReadOnly | QIODevice::Text)){
        QMessageBox::warning(this, "Błąd", "Nie można otworzyć pliku: " + filename);
        return;
    }

    QTextStream in(&file);
    while(!in.atEnd()){
        QString line = in.readLine();
        QStringList parts = line.split(",");
        if(parts.size() != 3) continue;
        DataPoint point;
        point.x = parts[0].toDouble();
        point.y = parts[1].toDouble();
        point.category = parts[2].toInt();
        trainingData.append(point);
    }

    file.close();
    normalizeData();
    dataLoaded = true;
    updatePlot();
}

void MainWindow::normalizeData(){
    if(trainingData.isEmpty()) return;

    minX = maxX = trainingData[0].x;
    minY = maxY = trainingData[0].y;

    for(const auto &point : trainingData){
        minX = qMin(minX, point.x);
        maxX = qMax(maxX, point.x);
        minY = qMin(minY, point.y);
        maxY = qMax(maxY, point.y);
    }

    for(auto &point : trainingData){
        point.normalized.setX((point.x - minX) / (maxX - minX));
        point.normalized.setY((point.y - minY) / (maxY - minY));
    }
}

KNNResult MainWindow::classify(const QPointF &point) const{
    KNNResult result;
    QVector<QPair<DataPoint, double>> distances;
    QPointF normalizedPoint((point.x() - minX) / (maxX - minX), (point.y() - minY) / (maxY - minY));

    for(const auto &trainPoint : trainingData){
        double dist = calculateDistance(normalizedPoint, trainPoint.normalized);
        distances.append(qMakePair(trainPoint, dist));
    }

    std::sort(distances.begin(), distances.end(), [](const QPair<DataPoint, double> &a, const QPair<DataPoint, double> &b){return a.second < b.second; });

    result.neighbors = distances.mid(0, qMin(k, distances.size()));

    if (useWeighted){
        QMap<int, double> categoryWeights;
        for (const auto &neighbor : result.neighbors){
            double weight = 1.0 / (neighbor.second * neighbor.second + 1e-10);
            categoryWeights[neighbor.first.category] += weight;
        }

        double maxWeight = -1;
        for (auto it = categoryWeights.begin(); it != categoryWeights.end(); ++it){
            if (it.value() > maxWeight){
                maxWeight = it.value();
                result.predictedCategory = it.key();
            }
        }
    } else{
        QMap<int, int> categoryCounts;
        for (const auto &neighbor : result.neighbors){
            categoryCounts[neighbor.first.category]++;
        }
        int maxCount = -1;
        for (auto it = categoryCounts.begin(); it != categoryCounts.end(); ++it){
            if (it.value() > maxCount){
                maxCount = it.value();
                result.predictedCategory = it.key();
            }
        }
    }

    return result;
}

double MainWindow::calculateDistance(const QPointF &a, const QPointF &b) const{
    if (useEuclidean){
        return std::sqrt(std::pow(a.x() - b.x(), 2) + std::pow(a.y() - b.y(), 2));
    } else{
        return std::abs(a.x() - b.x()) + std::abs(a.y() - b.y());
    }
}

QColor MainWindow::getCategoryColor(int category) const{
    switch (category){
    case 0: return Qt::red;
    case 1: return Qt::blue;
    case 2: return Qt::green;
    case 3: return Qt::yellow;
    case 4: return Qt::magenta;
    case 5: return Qt::cyan;
    default: return Qt::black;
    }
}

void MainWindow::paintEvent(QPaintEvent *event){
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    QRect plotArea = ui->plotFrame->geometry();
    painter.setViewport(plotArea);
    painter.setWindow(0, 0, plotArea.width(), plotArea.height());
    if(dataLoaded) {
        drawAxes(painter);
        drawTrainingData(painter);
        drawTestPoints(painter);
        drawNeighbors(painter);
    } else {
        painter.setPen(Qt::black);
        painter.setFont(QFont("Arial", 16));
        painter.drawText(QRect(0, 0, plotArea.width(), plotArea.height()),
                         Qt::AlignCenter,
                         "Witaj w klasyfikatorze k-NN!\n\n"
                         "Kliknij przycisk 'Wczytaj dane', aby rozpocząć");
    }
}

void MainWindow::drawAxes(QPainter &painter){
    int width = ui->plotFrame->width();
    int height = ui->plotFrame->height();
    painter.setPen(Qt::black);
    int margin = 50;
    painter.drawLine(margin, height - margin, width - margin, height - margin);
    painter.drawLine(margin, height - margin, margin, margin);
    painter.drawText(width - margin + 10, height - margin + 5, "X");
    painter.drawText(margin - 15, margin - 10, "Y");
}

void MainWindow::drawTrainingData(QPainter &painter){
    int width = ui->plotFrame->width();
    int height = ui->plotFrame->height();
    int margin = 50;
    for(const auto &point : trainingData){
        QPointF screenPos = convertDataToScreen(QPointF(point.x, point.y), width, height, margin);
        painter.setBrush(getCategoryColor(point.category));
        painter.setPen(Qt::black);
        painter.drawEllipse(screenPos, 5, 5);
    }
}

void MainWindow::drawTestPoints(QPainter &painter){
    int width = ui->plotFrame->width();
    int height = ui->plotFrame->height();
    int margin = 50;
    for(int i = 0; i < testPoints.size(); ++i){
        QPointF screenPos = convertDataToScreen(testPoints[i], width, height, margin);
        painter.setBrush(getCategoryColor(testCategories[i]));
        painter.setPen(Qt::black);
        painter.drawRect(QRectF(screenPos.x() - 5, screenPos.y() - 5, 10, 10));
        if(i == testPoints.size() - 1){
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(Qt::black, 2));
            painter.drawRect(QRectF(screenPos.x() - 6, screenPos.y() - 6, 12, 12));
        }
    }
}

void MainWindow::drawNeighbors(QPainter &painter){
    if (testPoints.isEmpty() || neighborsHistory.isEmpty()) return;
    int width = ui->plotFrame->width();
    int height = ui->plotFrame->height();
    int margin = 50;
    const auto &neighbors = neighborsHistory.last();
    QPointF testScreenPos = convertDataToScreen(testPoints.last(), width, height, margin);
    for(const auto &neighborPair : neighbors){
        const auto &neighbor = neighborPair.first;
        double distance = neighborPair.second;
        QPointF neighborScreenPos = convertDataToScreen(QPointF(neighbor.x, neighbor.y), width, height, margin);
        painter.setPen(QColor(150, 150, 150));
        painter.drawLine(testScreenPos, neighborScreenPos);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(Qt::red, 2));
        painter.drawEllipse(neighborScreenPos, 8, 8);
        painter.setPen(Qt::black);
        painter.drawText((testScreenPos + neighborScreenPos) / 2, QString::number(distance, 'f', 2));
    }
}

QPointF MainWindow::convertScreenToData(const QPointF &screenPoint, int width, int height, int margin) const{
    double x = (screenPoint.x() - margin) / (width - 2 * margin);
    double y = (height - screenPoint.y() - margin) / (height - 2 * margin);
    return QPointF(x * (maxX - minX) + minX, y * (maxY - minY) + minY);
}

QPointF MainWindow::convertDataToScreen(const QPointF &dataPoint, int width, int height, int margin) const{
    QPointF normalized((dataPoint.x() - minX) / (maxX - minX), (dataPoint.y() - minY) / (maxY - minY));
    return QPointF(margin + normalized.x() * (width - 2 * margin), height - margin - normalized.y() * (height - 2 * margin));
}

void MainWindow::mousePressEvent(QMouseEvent *event){
    if(event->button() == Qt::LeftButton && dataLoaded){
        QPointF mousePos = event->pos();
        QPointF plotPos = mousePos - ui->plotFrame->pos();
        int width = ui->plotFrame->width();
        int height = ui->plotFrame->height();
        int margin = 50;
        QPointF dataPoint = convertScreenToData(plotPos, width, height, margin);
        KNNResult result = classify(dataPoint);
        testPoints.append(dataPoint);
        testCategories.append(result.predictedCategory);
        neighborsHistory.append(result.neighbors);
        updatePlot();
    }
}


void MainWindow::updatePlot(){
    update();
}

void MainWindow::on_loadButton_clicked(){
    QString filename = QFileDialog::getOpenFileName(this, "Otwórz plik z danymi", "", "Pliki tekstowe (*.txt);;Wszystkie pliki (*)");
    if (!filename.isEmpty()){
        loadData(filename);
    }
}

void MainWindow::on_kSpinBox_valueChanged(int arg1){
    k = arg1;
    if (!testPoints.isEmpty()){
        KNNResult result = classify(testPoints.last());
        testCategories.last() = result.predictedCategory;
        neighborsHistory.last() = result.neighbors;
        updatePlot();
    }
}

void MainWindow::on_metricComboBox_currentIndexChanged(int index){
    useEuclidean = (index == 0);
    if (!testPoints.isEmpty()){
        KNNResult result = classify(testPoints.last());
        testCategories.last() = result.predictedCategory;
        neighborsHistory.last() = result.neighbors;
        updatePlot();
    }
}

void MainWindow::on_votingComboBox_currentIndexChanged(int index){
    useWeighted = (index == 1);
    if (!testPoints.isEmpty()){
        KNNResult result = classify(testPoints.last());
        testCategories.last() = result.predictedCategory;
        neighborsHistory.last() = result.neighbors;
        updatePlot();
    }
}
