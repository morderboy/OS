#include "MainWindow.h"

#include "ApiClient.h"

#include <QComboBox>
#include <QCursor>
#include <QDateTime>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QCloseEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QMessageBox>
#include <QPen>
#include <QPushButton>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QScreen>
#include <qwt_plot.h>
#include <qwt_plot_curve.h>
#include <qwt_plot_grid.h>
#include <qwt_scale_engine.h>

#include <qwt_scale_draw.h>
#include <QDateTime>

class QwtDateScaleDraw : public QwtScaleDraw {
public:
    QwtText label(double value) const override {
        QDateTime dt = QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(value));
        return dt.toString("dd.MM HH:mm");
    }
};

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      api_(new ApiClient(this)),
      timer_(new QTimer(this)) {
    api_->setBaseUrl(QUrl(QStringLiteral("http://localhost:8080")));
    setupUi();
    setWindowFlag(Qt::FramelessWindowHint, true);
    setWindowFlag(Qt::WindowStaysOnTopHint, true);
    setCursor(Qt::BlankCursor);
    if (auto screen = QGuiApplication::primaryScreen()) {
        const auto geom = screen->geometry();
        setGeometry(geom);
        setMinimumSize(geom.size());
    } else {
        setGeometry(0, 0, 1920, 1080);
        setMinimumSize(1920, 1080);
    }

    connect(api_, &ApiClient::currentReceived, this, &MainWindow::onCurrent);
    connect(api_, &ApiClient::statsReceived, this, &MainWindow::onStats);
    connect(api_, &ApiClient::requestFailed, this, &MainWindow::onError);

    timer_->setInterval(1000);
    connect(timer_, &QTimer::timeout, this, &MainWindow::onPoll);
    timer_->start();

    requestData();
}

void MainWindow::setupUi() {
    const QColor bg = QColor(15, 23, 42);
    const QColor cardBg = QColor(30, 41, 59);
    const QColor text = QColor(226, 232, 240);
    const QColor accent = QColor(96, 165, 250);
    const QColor muted = QColor(148, 163, 184);

    auto* central = new QWidget(this);
    central->setStyleSheet("background-color: #0f172a;");
    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);

    auto* topRow = new QHBoxLayout();
    topRow->setSpacing(24);

    currentLabel_ = new QLabel("— °C", this);
    currentLabel_->setStyleSheet(QString(
        "font-size: 28px; font-weight: 600; color: %1; background: %2; "
        "padding: 16px; border-radius: 12px; min-width: 280px;")
        .arg(accent.name()).arg(cardBg.name()));
    topRow->addWidget(currentLabel_);

    auto* controls = new QHBoxLayout();
    controls->setSpacing(12);

    auto addLabel = [&](const QString& text) {
        auto* label = new QLabel(text, this);
        label->setStyleSheet(QString("font-size: 14px; color: %1;").arg(muted.name()));
        return label;
    };

    controls->addWidget(addLabel("Диапазон:"));
    rangeCombo_ = new QComboBox(this);
    rangeCombo_->addItem("1 час", QVariant::fromValue<qint64>(60LL * 60 * 1000));
    rangeCombo_->addItem("24 часа", QVariant::fromValue<qint64>(24LL * 60 * 60 * 1000));
    rangeCombo_->addItem("30 дней", QVariant::fromValue<qint64>(30LL * 24 * 60 * 60 * 1000));
    styleComboBox(rangeCombo_, cardBg, text, accent);

    controls->addWidget(rangeCombo_);

    controls->addWidget(addLabel("Агрегация:"));
    bucketCombo_ = new QComboBox(this);
    bucketCombo_->addItem("Сырые", "raw");
    bucketCombo_->addItem("Почасовые", "hourly");
    bucketCombo_->addItem("Дневные", "daily");
    styleComboBox(bucketCombo_, cardBg, text, accent);

    controls->addWidget(bucketCombo_);

    liveBtn_ = new QPushButton("Live", this);
    liveBtn_->setCheckable(true);
    liveBtn_->setChecked(true);
    styleButton(liveBtn_, cardBg, text, accent, true);

    refreshBtn_ = new QPushButton("Обновить", this);
    styleButton(refreshBtn_, cardBg, text, accent, false);

    controls->addWidget(liveBtn_);
    controls->addWidget(refreshBtn_);
    topRow->addLayout(controls);
    topRow->addStretch(1);

    layout->addLayout(topRow);

    plot_ = new QwtPlot(this);
    plot_->setCanvasBackground(bg);
    plot_->setStyleSheet("border: none;");

    plot_->setAxisScaleDraw(QwtPlot::xBottom, new QwtDateScaleDraw());
    plot_->setAxisLabelRotation(QwtPlot::xBottom, 0);
    plot_->setAxisLabelAlignment(QwtPlot::xBottom, Qt::AlignLeft);

    QPen gridPen(muted);
    gridPen.setStyle(Qt::DashLine);
    gridPen.setWidthF(0.5);
    plot_->setAxisScaleEngine(QwtPlot::yLeft, new QwtLinearScaleEngine());
    plot_->enableAxis(QwtPlot::xBottom);
    plot_->enableAxis(QwtPlot::yLeft);

    auto* grid = new QwtPlotGrid();
    grid->setPen(gridPen);
    grid->attach(plot_);

    curve_ = new QwtPlotCurve();
    curve_->setPen(QPen(accent, 2));
    curve_->setRenderHint(QwtPlotItem::RenderAntialiased);
    curve_->attach(plot_);

    layout->addWidget(plot_, 3);

    table_ = new QTableWidget(this);
    table_->setColumnCount(2);
    table_->setHorizontalHeaderLabels({"Время", "Температура, °C"});
    table_->horizontalHeader()->setStretchLastSection(true);
    table_->horizontalHeader()->setVisible(true);
    table_->verticalHeader()->setVisible(false);
    table_->setShowGrid(false);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setStyleSheet(QString(
        "QTableWidget { background: %1; color: %2; border: none; gridline-color: %3; }"
        "QHeaderView::section { background: %1; color: %4; padding: 8px; border: none; }"
        "QTableWidget::item { padding: 8px; }"
        "QTableWidget::item:selected { background: %5; }")
        .arg(cardBg.name())
        .arg(text.name())
        .arg(muted.darker(150).name())
        .arg(muted.name())
        .arg(accent.lighter(150).name()));

    layout->addWidget(table_, 2);

    setCentralWidget(central);
    setWindowTitle(QStringLiteral("Lab7 Kiosk"));
}

void MainWindow::styleComboBox(QComboBox* cb, const QColor& bg, const QColor& text, const QColor& accent) {
    cb->setStyleSheet(QString(
        "QComboBox { background: %1; color: %2; border: 1px solid %3; border-radius: 6px; padding: 6px 12px; }"
        "QComboBox:hover { border: 1px solid %4; }"
        "QComboBox::drop-down { border: none; width: 20px; }"
        "QComboBox QAbstractItemView { background: %1; color: %2; selection-background-color: %5; }")
        .arg(bg.name())
        .arg(text.name())
        .arg(bg.darker(120).name())
        .arg(accent.name())
        .arg(accent.name()));
}

void MainWindow::styleButton(QPushButton* btn, const QColor& bg, const QColor& text, const QColor& accent, bool isCheckable) {
    if (isCheckable) {
        btn->setStyleSheet(QString(
            "QPushButton { background: %1; color: %2; border: 1px solid %3; border-radius: 6px; padding: 6px 16px; }"
            "QPushButton:hover { border: 1px solid %4; }"
            "QPushButton:checked { background: %4; color: %5; font-weight: bold; }")
            .arg(bg.name())
            .arg(text.name())
            .arg(bg.darker(120).name())
            .arg(accent.name())
            .arg(bg.name()));
    } else {
        btn->setStyleSheet(QString(
            "QPushButton { background: %1; color: %2; border: 1px solid %3; border-radius: 6px; padding: 6px 16px; }"
            "QPushButton:hover { background: %4; border: 1px solid %4; }")
            .arg(bg.name())
            .arg(text.name())
            .arg(bg.darker(120).name())
            .arg(accent.name()));
    }
}

void MainWindow::onPoll() {
    if (liveMode_) {
        requestData();
    }
}

void MainWindow::onCurrent(double value, qint64 epochMs) {
    const auto dt = QDateTime::fromMSecsSinceEpoch(epochMs);
    currentLabel_->setText(QString("%1 °C @ %2").arg(value, 0, 'f', 2).arg(dt.toString("dd.MM HH:mm:ss")));
}

void MainWindow::onStats(const QString& bucket, const QVector<Point>& pts) {
    Q_UNUSED(bucket);
    QVector<QPointF> poly;
    poly.reserve(pts.size());
    for (const auto& p : pts) {
        poly.push_back(QPointF(p.t, p.v));
    }
    curve_->setSamples(poly);
    plot_->replot();

    table_->setRowCount(static_cast<int>(pts.size()));
    int row = 0;
    for (auto it = pts.crbegin(); it != pts.crend(); ++it, ++row) {
        const auto dt = QDateTime::fromMSecsSinceEpoch(it->t).toString("dd.MM HH:mm:ss");
        table_->setItem(row, 0, new QTableWidgetItem(dt));
        table_->setItem(row, 1, new QTableWidgetItem(QString::number(it->v, 'f', 2)));
    }
}

void MainWindow::onError(const QString& msg) {
    QMessageBox::warning(this, tr("Ошибка запроса"), msg);
}

void MainWindow::onLive() {
    liveMode_ = liveBtn_->isChecked();
    if (liveMode_) {
        requestData();
    }
}

void MainWindow::onRefresh() {
    requestData();
}

void MainWindow::closeEvent(QCloseEvent* event) {
    event->ignore();
}

void MainWindow::keyPressEvent(QKeyEvent* event) {
    const auto mods = event->modifiers();
    if ((event->key() == Qt::Key_F4 && mods.testFlag(Qt::AltModifier)) ||
        (event->key() == Qt::Key_Tab && mods.testFlag(Qt::AltModifier)) ||
        (event->key() == Qt::Key_Escape) ||
        (event->key() == Qt::Key_Q && mods.testFlag(Qt::ControlModifier))) {
        event->accept();
        return;
    }
    QMainWindow::keyPressEvent(event);
}

void MainWindow::requestData() {
    api_->fetchCurrent();
    const auto now = nowMs();
    const auto span = rangeCombo_->currentData().toLongLong();
    const auto start = now - span;
    const auto bucket = bucketCombo_->currentData().toString();
    api_->fetchStats(bucket, start, now);
}

qint64 MainWindow::nowMs() const {
    return QDateTime::currentMSecsSinceEpoch();
}