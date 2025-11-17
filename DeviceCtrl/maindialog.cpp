#include "maindialog.h"
#include "ui_maindialog.h"
#include <QMessageBox>
#include <QRandomGenerator>


MainDialog::MainDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::MainDialog)
{
    ui->setupUi(this);

    m_mqtt = new QMqttClient(this);

    m_mqtt->setHostname("dev.itmojun.com");
    m_mqtt->setPort(1883);

    quint32 randomValue = QRandomGenerator::global()->generate();
    // qDebug() << randomValue;

    m_mqtt->setClientId(QString("qtclient_%1").arg(randomValue));

    connect(m_mqtt, &QMqttClient::connected, this, &MainDialog::onConnected);
    connect(m_mqtt, &QMqttClient::disconnected, this, &MainDialog::onDisconnected);
    connect(m_mqtt, &QMqttClient::messageReceived, this, &MainDialog::onMessageReceived);

    m_mqtt->connectToHost();  // 连接 MQTT Broker

}

MainDialog::~MainDialog()
{
    delete ui;
}

void MainDialog::onDisconnected()
{
    QMessageBox::critical(this, "君哥提示", "连接 MQTT Broker 失败！");
}

void MainDialog::onConnected()
{
    qDebug() << "Connected to broker";

    // 订阅传感器主题（简历中体现出来）
    auto subscription = m_mqtt->subscribe(QString("itmojun/sensor/+"));
    if (!subscription) {
        qDebug() << "Failed to subscribe";
        return;
    }

    // 订阅设备状态主题（简历中体现出来）
    subscription = m_mqtt->subscribe(QString("itmojun/state/+"));
        if (!subscription) {
            qDebug() << "Failed to subscribe";
            return;
        }

    // 在订阅主题之后，让风扇主动汇报一下自己当前的状态
    m_mqtt->publish(QString("itmojun/smart_plug/cmd/1"), "q1");
}


void MainDialog::onMessageReceived(const QByteArray &message, const QMqttTopicName &topic)
{
    qDebug() << "Received message:" << message << "from topic:" << topic.name();

    if(topic.name() == "itmojun/state/lamp")
    {
        if(message == "0")
        {
            ui->btnLampOn->setText("开 灯");
        }
        else if(message == "1")
        {
            ui->btnLampOn->setText("关 灯");
        }
    }


    if(topic.name() == "itmojun/state/smart_plug_1")
    {
        QString state = QString::fromUtf8(message);

        if(state == "n1")
        {
            ui->btnFanOn->setText("关 闭 风 扇");
        }
        else if(state == "f1")
        {
            ui->btnFanOn->setText("打 开 风 扇");
        }
    }


    if(topic.name() == "itmojun/sensor/dht11")
    {
        QStringList th = QString::fromUtf8(message).split('_');

        ui->labelwendu->setText(QString("教室温度：%1 ℃").arg(th[0]));
        ui->labelshidu->setText(QString("教室湿度：%1 %RH").arg(th[1]));
    }
}


void MainDialog::on_btnLampOn_clicked()
{
    if(ui->btnLampOn->text() == "开 灯")
        m_mqtt->publish(QString("itmojun/cmd"), "e");
    else if(ui->btnLampOn->text() == "关 灯")
        m_mqtt->publish(QString("itmojun/cmd"), "f");
}

void MainDialog::on_btnFanOn_clicked()
{
    if(ui->btnFanOn->text() == "打 开 风 扇")
        m_mqtt->publish(QString("itmojun/smart_plug/cmd/1"), "a1");
    else if(ui->btnFanOn->text() == "关 闭 风 扇")
        m_mqtt->publish(QString("itmojun/smart_plug/cmd/1"), "b1");
}
