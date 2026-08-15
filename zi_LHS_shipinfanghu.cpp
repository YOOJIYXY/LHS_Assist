#include "zi_LHS_shipinfanghu.h"
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QDebug>

zi_LHS_shipinfanghu::zi_LHS_shipinfanghu(QWidget* parent)
	: QWidget(parent),
	m_healthWindow(nullptr),
	m_netMgr(new QNetworkAccessManager(this))
{
	ui.setupUi(this);

	// 连接网络信号
	connect(m_netMgr, &QNetworkAccessManager::finished,
		this, &zi_LHS_shipinfanghu::onNetReply);
}

zi_LHS_shipinfanghu::~zi_LHS_shipinfanghu()
{
	delete m_netMgr;
}

// 设置健康信息窗口指针
void zi_LHS_shipinfanghu::setHealthInfoWindow(zi_LHS_jiankangxinxi* healthWindow)
{
	m_healthWindow = healthWindow;
}

// 设置登录账号
void zi_LHS_shipinfanghu::setLoginAccount(const QString& account)
{
	m_loginAccount = account;

	// 构建健康信息文件路径
	QDir healthDir(QCoreApplication::applicationDirPath() + "/Jiankangxinxi");
	m_txtFilePath = healthDir.absolutePath() + "/" + account + "_jiankangxinxi.txt";

	// 加载健康信息
	loadHealthInfo();
}

// 加载健康信息
void zi_LHS_shipinfanghu::loadHealthInfo()
{
	QString dangqian = getDangqianFromHealthFile();
	QString guominfood = getGuominfoodFromHealthFile();

	// 更新UI显示
	if (!dangqian.isEmpty()) {
		ui.shipinbin->setText(dangqian);
	}
	else {
		ui.shipinbin->setText("暂无当前疾病");
	}

	if (!guominfood.isEmpty()) {
		ui.shipinnoeat->setText(guominfood);
	}
	else {
		ui.shipinnoeat->setText("暂无过敏食品");
	}
}

// 从健康信息文件获取当前疾病
QString zi_LHS_shipinfanghu::getDangqianFromHealthFile()
{
	if (m_txtFilePath.isEmpty() || !QFile::exists(m_txtFilePath)) {
		return "";
	}

	QFile file(m_txtFilePath);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
		qDebug() << "读取健康信息文件失败：" << file.errorString();
		return "";
	}

	QTextStream in(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
	in.setEncoding(QStringConverter::Utf8);
#endif
	QString jsonStr = in.readAll();
	file.close();

	QJsonDocument doc = QJsonDocument::fromJson(jsonStr.toUtf8());
	if (doc.isNull()) {
		return "";
	}

	QJsonObject jsonObj = doc.object();
	return jsonObj["dangqian"].toString();
}

// 从健康信息文件获取过敏食品
QString zi_LHS_shipinfanghu::getGuominfoodFromHealthFile()
{
	if (m_txtFilePath.isEmpty() || !QFile::exists(m_txtFilePath)) {
		return "";
	}

	QFile file(m_txtFilePath);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
		qDebug() << "读取健康信息文件失败：" << file.errorString();
		return "";
	}

	QTextStream in(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
	in.setEncoding(QStringConverter::Utf8);
#endif
	QString jsonStr = in.readAll();
	file.close();

	QJsonDocument doc = QJsonDocument::fromJson(jsonStr.toUtf8());
	if (doc.isNull()) {
		return "";
	}

	QJsonObject jsonObj = doc.object();
	return jsonObj["guominfood"].toString();
}

// 返回按钮
void zi_LHS_shipinfanghu::on_tuichu_clicked()
{
	emit fanhuiClicked();
	this->hide();
}

// 查询按钮 - 核心功能
void zi_LHS_shipinfanghu::on_cha_clicked()
{
	qDebug() << "食品防护窗口：查询按钮被点击";

	// 获取当前疾病和过敏食品
	QString dangqian = ui.shipinbin->text();
	QString guominfood = ui.shipinnoeat->text();

	qDebug() << "UI显示的当前疾病：" << dangqian;
	qDebug() << "UI显示的过敏食品：" << guominfood;

	// 如果直接从文件读取失败，尝试从健康窗口获取
	if ((dangqian.isEmpty() || dangqian == "暂无当前疾病") && m_healthWindow) {
		// 这里需要通过适当的方式从健康窗口获取数据
		// 由于zi_LHS_jiankangxinxi没有提供直接获取数据的方法，
		// 我们可以重新从文件读取
		dangqian = getDangqianFromHealthFile();
		if (dangqian.isEmpty()) dangqian = "无";
	}

	if ((guominfood.isEmpty() || guominfood == "暂无过敏食品") && m_healthWindow) {
		guominfood = getGuominfoodFromHealthFile();
		if (guominfood.isEmpty()) guominfood = "无";
	}

	// 构建提示消息 - 将两段话合并为一个问题
    QString combinedMessage = QString("请按照以下格式回答：\n\n"
        "饮食建议：\n"
        "[在这里给出不超过40字的饮食建议]\n\n"
        "食谱推荐：\n"
        "[在这里给出不超过500字的食谱推荐，最多四个选择，附带食材和烹饪方式]\n\n"
        "我的情况是：我目前患有%1，且我不吃%2。")
        .arg(dangqian.isEmpty() ? "无" : dangqian)
        .arg(guominfood.isEmpty() ? "无" : guominfood);

	qDebug() << "发送给API的消息：" << combinedMessage;

	// 显示加载提示
	ui.jianyi->setText("正在生成饮食建议...");
	ui.shipu->setPlainText("正在生成推荐食谱...");

	// 构建API请求JSON - 按照火山引擎方舟API格式
	QJsonObject jsonObj;
	jsonObj["model"] = "doubao-seed-1-8-251228";

	// 构建messages数组
	QJsonArray messagesArray;

	// 构建content数组
	QJsonArray contentArray;

	// 添加文本内容
	QJsonObject textContent;
	textContent["type"] = "text";
	textContent["text"] = combinedMessage;
	contentArray.append(textContent);

	// 构建消息对象
	QJsonObject messageObj;
	messageObj["role"] = "user";
	messageObj["content"] = contentArray;

	messagesArray.append(messageObj);

	jsonObj["messages"] = messagesArray;

	QJsonDocument doc(jsonObj);
	QByteArray data = doc.toJson();

	qDebug() << "API请求数据：" << data;

	// 设置API请求 - 火山引擎方舟API
	QString apiUrl = "https://ark.cn-beijing.volces.com/api/v3/chat/completions";
	QNetworkRequest request;
	request.setUrl(QUrl(apiUrl));
	request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

	// 添加认证头 - 使用您提供的Bearer Token
	QString authHeader = "Bearer d649c891-705e-4801-8fb1-a59a45aec9a9";
	request.setRawHeader("Authorization", authHeader.toUtf8());

	// 发送请求
	m_netMgr->post(request, data);
}

// 网络请求回调
void zi_LHS_shipinfanghu::onNetReply(QNetworkReply* reply)
{
    qDebug() << "食品防护窗口：收到网络回复";

    if (reply->error() != QNetworkReply::NoError) {
        QString errorMsg = reply->errorString();
        ui.jianyi->setText("请求失败: " + errorMsg);
        ui.shipu->setPlainText("请检查网络连接或API配置");
        qDebug() << "网络请求错误：" << errorMsg;
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    QString responseStr = QString::fromUtf8(data);
    qDebug() << "API原始响应：" << responseStr;

    QJsonDocument doc = QJsonDocument::fromJson(data);

    if (doc.isNull()) {
        ui.jianyi->setText("API返回数据解析失败");
        ui.shipu->setPlainText("请检查API返回格式");
        qDebug() << "API返回数据解析失败";
        reply->deleteLater();
        return;
    }

    QJsonObject jsonObj = doc.object();
    QString fullResponse = "";

    qDebug() << "JSON对象keys：" << jsonObj.keys();

    // 解析API响应 - 火山引擎方舟API格式
    if (jsonObj.contains("choices") && jsonObj["choices"].isArray()) {
        QJsonArray choices = jsonObj["choices"].toArray();
        if (!choices.isEmpty()) {
            QJsonObject firstChoice = choices[0].toObject();
            qDebug() << "choice对象keys：" << firstChoice.keys();

            if (firstChoice.contains("message") && firstChoice["message"].isObject()) {
                QJsonObject message = firstChoice["message"].toObject();
                qDebug() << "message对象keys：" << message.keys();

                // 火山引擎的content可能是数组或字符串
                if (message.contains("content")) {
                    QJsonValue contentValue = message["content"];

                    if (contentValue.isString()) {
                        fullResponse = contentValue.toString();
                    }
                    else if (contentValue.isArray()) {
                        QJsonArray contentArray = contentValue.toArray();
                        if (!contentArray.isEmpty()) {
                            // 取第一个元素，假设是文本
                            QJsonObject contentObj = contentArray[0].toObject();
                            if (contentObj.contains("text")) {
                                fullResponse = contentObj["text"].toString();
                            }
                        }
                    }

                    qDebug() << "API返回内容：" << fullResponse;
                }
            }
        }
    }
    else if (jsonObj.contains("result") && jsonObj["result"].isObject()) {
        // 另一种可能的响应格式
        QJsonObject result = jsonObj["result"].toObject();
        if (result.contains("output") && result["output"].isObject()) {
            QJsonObject output = result["output"].toObject();
            if (output.contains("text")) {
                fullResponse = output["text"].toString();
            }
        }
    }
    else if (jsonObj.contains("output") && jsonObj["output"].isObject()) {
        // 再一种可能的响应格式
        QJsonObject output = jsonObj["output"].toObject();
        if (output.contains("text")) {
            fullResponse = output["text"].toString();
        }
    }
    else if (jsonObj.contains("text")) {
        // 直接包含text字段
        fullResponse = jsonObj["text"].toString();
    }

    if (fullResponse.isEmpty()) {
        ui.jianyi->setText("API返回内容为空");
        ui.shipu->setPlainText("请重试或检查API配置");
        qDebug() << "API返回内容为空，完整响应：" << responseStr;
        reply->deleteLater();
        return;
    }

    // 分离饮食建议和食谱
    QString dietAdvice = "";
    QString recipes = "";

    // 尝试不同的分隔符来分离两部分内容
    QStringList separators = { "\n\n", "\n第二段话", "第二段话", "食谱推荐", "食谱：", "推荐食谱：" };

    bool foundSeparator = false;
    for (const QString& separator : separators) {
        if (fullResponse.contains(separator)) {
            QStringList parts = fullResponse.split(separator);
            if (parts.size() >= 2) {
                // 第一部分是饮食建议
                dietAdvice = parts[0].trimmed();
                // 剩余部分是食谱
                recipes = parts.mid(1).join(separator).trimmed();
                foundSeparator = true;
                break;
            }
        }
    }

    // 如果没有找到分隔符，尝试基于关键词分割
    if (!foundSeparator) {
        // 查找可能的食谱开始位置
        int recipeStart = -1;
        QStringList recipeKeywords = { "推荐食谱", "食谱推荐", "食谱：", "今日食谱", "可以尝试", "建议选择" };

        for (const QString& keyword : recipeKeywords) {
            recipeStart = fullResponse.indexOf(keyword);
            if (recipeStart != -1) {
                dietAdvice = fullResponse.left(recipeStart).trimmed();
                recipes = fullResponse.mid(recipeStart).trimmed();
                foundSeparator = true;
                break;
            }
        }

        // 如果仍然没有找到，使用整个响应作为饮食建议
        if (!foundSeparator) {
            dietAdvice = fullResponse;
            recipes = "请查看饮食建议获取详细信息";
        }
    }

    // 清理文本，移除可能的Markdown标记
    dietAdvice = dietAdvice.replace("**", "").replace("*", "").replace("###", "").replace("##", "").replace("#", "");
    recipes = recipes.replace("**", "").replace("*", "").replace("###", "").replace("##", "").replace("#", "");

    // 更新UI
    ui.jianyi->setText(dietAdvice);
    ui.shipu->setPlainText(recipes);

    reply->deleteLater();
}