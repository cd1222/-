#include "widget.h"
#include "ui_widget.h"
#include <QSerialPortInfo>
#include <QDebug>
#include <QMessageBox>
#include <QTimer>
#include <QFileDialog>
#include <QDateTime>

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
{
    ui->setupUi(this);

    serialPort = new QSerialPort(this);
    timer = new QTimer(this);
    QTimer *getSysTimeTimer = new QTimer(this);
    connect(getSysTimeTimer,SIGNAL(timeout()),this,SLOT(time_reflash()));
    getSysTimeTimer->start(1000);

    writeCntTotal = 0;
    readCntTotal = 0;
    serialStatus = false;
    ui->btnSendContext->setEnabled(false);
    ui->checkBSendInTime->setEnabled(false);
    isTimeShow = false;

    connect(serialPort,&QSerialPort::readyRead,this,&Widget::on_SerialData_readyToRead);
    connect(timer,&QTimer::timeout,[=](){
        on_btnSendContext_clicked();
    });

    ui->comboBox_boautrate->setCurrentIndex(6);
    ui->comboBox_databit->setCurrentIndex(3);

    //this->setLayout(ui->Widget);
    QList<QSerialPortInfo> serialList = QSerialPortInfo::availablePorts();
    for (QSerialPortInfo serialInfo : serialList)
    {
        qDebug() << serialInfo.portName();
        ui->comboBox_serialnum->addItem(serialInfo.portName());
    }
}

Widget::~Widget()
{
    delete ui;
}


void Widget::on_btnCloseOrOpenSerial_clicked()
{
    if(!serialStatus)
    {
        //串口
        serialPort->setPortName(ui->comboBox_serialnum->currentText());
        //波特率
        serialPort->setBaudRate(ui->comboBox_boautrate->currentText().toInt());
        //数据位
        serialPort->setDataBits(QSerialPort::DataBits(
                                    ui->comboBox_databit->currentText().toInt()));
        //校验位
        switch (ui->comboBox_jiaoyan->currentIndex()) {
        case 0:serialPort->setParity(QSerialPort::NoParity);
            break;
        case 1:serialPort->setParity(QSerialPort::EvenParity);
            break;
        case 2:serialPort->setParity(QSerialPort::MarkParity);
            break;
        case 3:serialPort->setParity(QSerialPort::OddParity);
            break;
        case 4:serialPort->setParity(QSerialPort::SpaceParity);
            break;

            default:serialPort->setParity(QSerialPort::UnknownParity);
            break;
        }
        //停止位
        serialPort->setStopBits(QSerialPort::StopBits(
                                    ui->comboBox_stopbit->currentText().toInt()));
        //流控
        if(ui->comboBox_filecon->currentText() == "None"){
            serialPort->setFlowControl(QSerialPort::NoFlowControl);
        }

        //打开串口
        if(serialPort->open(QIODevice::ReadWrite)){
            qDebug()<<"serial open success";
            ui->comboBox_databit->setEnabled(false);
            ui->comboBox_filecon->setEnabled(false);
            ui->comboBox_jiaoyan->setEnabled(false);
            ui->comboBox_stopbit->setEnabled(false);
            ui->comboBox_boautrate->setEnabled(false);
            ui->comboBox_serialnum->setEnabled(false);
            ui->btnSendContext->setEnabled(true);
            ui->checkBSendInTime->setEnabled(true);
            ui->btnCloseOrOpenSerial->setText("关闭串口");
            serialStatus = true;
        }else{
             QMessageBox msgBox;
             msgBox.setWindowTitle("打开串口错误");
             msgBox.setText("串口被占用");
             msgBox.exec();
        }
    }else
    {
        serialPort->close();
        ui->comboBox_databit->setEnabled(true);
        ui->comboBox_filecon->setEnabled(true);
        ui->comboBox_jiaoyan->setEnabled(true);
        ui->comboBox_stopbit->setEnabled(true);
        ui->comboBox_boautrate->setEnabled(true);
        ui->comboBox_serialnum->setEnabled(true);
        ui->btnCloseOrOpenSerial->setText("打开串口");
        serialStatus = false;
        ui->btnSendContext->setEnabled(false);
        ui->checkBSendInTime->setEnabled(false);
        ui->checkBSendInTime->setCheckState(Qt::Unchecked);
        ui->lineEditTimeeach->setEnabled(true);
        ui->lineEditSendContext->setEnabled(true);

    }



}

void Widget::on_btnSendContext_clicked()
{
    int writeCnt = 0;
    //const char* sendData = ui->lineEditSendContext->text().toStdString().c_str();
    const char* sendData = ui->lineEditSendContext->text().toLocal8Bit().constData();
    writeCnt = serialPort->write(sendData);
    if(writeCnt == -1){
        ui->labelSendStatus->setText("SendError");
    }else{
        writeCntTotal += writeCnt;
        qDebug()<<"send ok" << sendData;

        if(strcmp(sendData,sendBak.toStdString().c_str()) !=0)
        {
            if(isTimeShow)
                ui->textEditRecord->append("{"+myTime+"}"+sendData);
            else
                ui->textEditRecord->append(sendData);
            sendBak = QString::fromUtf8(sendData);
        }


        ui->labelSendStatus->setText("SendOk");
        //ui->labelSendcnt->setNum(writeCntTotal);
        ui->labelSendcnt->setText("Sent:"+QString::number(writeCntTotal));
    }

}

void Widget::on_SerialData_readyToRead()
{
int readCnt = 0;
QString recMessage = serialPort->readAll();
if(recMessage != NULL)
{
if(ui->checkBHexDisplay->isChecked())
{
    QByteArray tmpHexString = recMessage.toUtf8().toHex();
    QString tmpStringHex = ui->textEditRev->toPlainText();
    tmpHexString = tmpStringHex.toUtf8() + tmpHexString;

    ui->textEditRev->setText(QString::fromUtf8(tmpHexString));
}else
{
if(ui->checkBrevTime->checkState() == Qt::Unchecked)
    ui->textEditRev->append(recMessage);
else if(ui->checkBrevTime->checkState() == Qt::Checked)
{
    getSysTime();
    ui->textEditRev->append("{"+myTime+"}"+recMessage);
}

readCnt = recMessage.size();
//readCntTotal += readCnt;
//qDebug()<<"get message" << recMessage;
//if(isTimeShow)
//ui->textEditRev->append(recMessage);
//else
//ui->textEditRev->append("{"+myTime+"}"+recMessage);
////ui->labelRevcnt->setNum(readCntTotal);
ui->labelRevcnt->setText("Rev:"+QString::number(readCntTotal));
}
}

}

void Widget::on_checkBSendInTime_clicked(bool checked)
{
    if(checked)
    {
        ui->lineEditTimeeach->setEnabled(false);
        ui->lineEditSendContext->setEnabled(false);
        timer->start(ui->lineEditTimeeach->text().toInt());
    }else{
        timer->stop();
        ui->lineEditTimeeach->setEnabled(true);
        ui->lineEditSendContext->setEnabled(true);
    }
}

void Widget::on_btnrevClear_clicked()
{
    ui->textEditRev->setText("");
}

void Widget::on_btnrevSave_clicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, tr("Save File"),
                               "C:/Qt/SerialTool/serialData.txt",
                               tr("Text files (*.txt)"));
    if(fileName != NULL){
        QFile file(fileName);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
            return;

        QTextStream out(&file);
        out << ui->textEditRev->toPlainText();
        file.close();
    }
}

void Widget::time_reflash()
{
    getSysTime();
    ui->labelCurrentTime->setText(myTime);
}

void Widget::getSysTime()
{
    QDateTime currentTime = QDateTime::currentDateTime();
    QDate date = currentTime.date();
    int year = date.year();
    int month = date.month();
    int day = date.day();
    QTime time = currentTime.time();
    int hour = time.hour();
    int minute = time.minute();
    int second = time.second();

    myTime = QString("%1-%2-%3 %4:%5:%6")
            .arg(year,2,10,QChar('0'))
            .arg(month,2,10,QChar('0'))
            .arg(day,2,10,QChar('0'))
            .arg(hour,2,10,QChar('0'))
            .arg(minute,2,10,QChar('0'))
            .arg(second,2,10,QChar('0'));
    qDebug()<<"time :"<<myTime;
}

void Widget::on_checkBrevTime_clicked(bool checked)
{
    isTimeShow = checked;
}

void Widget::on_checkBHexDisplay_clicked(bool checked)
{
    if(checked)
    {
        QString tmp = ui->textEditRev->toPlainText();
        QByteArray qtmp = tmp.toUtf8();
        qtmp = qtmp.toHex();
        ui->textEditRev->setText(QString::fromUtf8(qtmp));
    }
    else
    {
        QString tmp = ui->textEditRev->toPlainText();
        QByteArray qtmp = tmp.toUtf8();
        qtmp = QByteArray::fromHex(qtmp);
        ui->textEditRev->setText(QString::fromUtf8(qtmp));
    }
}
