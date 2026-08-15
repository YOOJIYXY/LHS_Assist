#pragma once
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QDebug>
#include <QCoreApplication>
#include <QVariantMap>

class DbHelper {
public:
    // 获取唯一数据库连接
    static QSqlDatabase getDbConnection() {
        // 固定连接名，避免重复创建
        const QString connName = "LHSAssist_MySQL_Conn";
        if (QSqlDatabase::contains(connName)) {
            QSqlDatabase db = QSqlDatabase::database(connName);
            // 如果连接断开，重新打开
            if (db.isOpen()) {
                return db;
            }
            else {
                db.open();
                return db;
            }
        }

        // 1. 检查MySQL驱动是否存在
        if (!QSqlDatabase::drivers().contains("QMYSQL")) {
            QMessageBox::critical(nullptr, "驱动错误", "未找到MySQL驱动！请确认已复制libmysql.dll到程序运行目录");
            return QSqlDatabase();
        }

        // 2. 创建连接
        QSqlDatabase db = QSqlDatabase::addDatabase("QMYSQL", connName);
        db.setDatabaseName("LHSAssist");  // 库名
        db.setHostName("localhost");     // 本地数据库
        db.setPort(3306);                // MySQL默认端口
        db.setUserName("root");          // 你的MySQL用户名
        db.setPassword(qEnvironmentVariable("LHS_ASSIST_DB_PASSWORD"));  // 数据库密码改为环境变量读取，避免明文入库
        db.setConnectOptions("MYSQL_OPT_RECONNECT=1"); // 自动重连

        // 3. 打开连接并返回
        if (!db.open()) {
            QString errMsg = QString("数据库连接失败：%1").arg(db.lastError().text());
            QMessageBox::critical(nullptr, "连接错误", errMsg);
            qDebug() << errMsg;
            return QSqlDatabase();
        }
        return db;
    }

    // 执行SQL语句
    static bool execSql(const QString& sql, const QVariantMap& params = QVariantMap()) {
        QSqlDatabase db = getDbConnection();
        if (!db.isOpen()) {
            return false;
        }

        QSqlQuery query(db);
        query.prepare(sql);
        // 绑定参数（防止SQL注入）
        for (auto it = params.begin(); it != params.end(); ++it) {
            query.bindValue(it.key(), it.value());
        }

        if (!query.exec()) {
            QString errMsg = QString("SQL执行失败：%1 \nSQL语句：%2").arg(query.lastError().text()).arg(sql);
            QMessageBox::critical(nullptr, "SQL错误", errMsg);
            qDebug() << errMsg;
            return false;
        }
        return true;
    }

    // 校验账号密码（登录专用）
    static bool checkUserLogin(const QString& zhanghu, const QString& mima) {
        QSqlDatabase db = getDbConnection();
        if (!db.isOpen()) {
            return false;
        }

        QSqlQuery query(db);
        query.prepare("SELECT 1 FROM YonghuZhanghaoANDmima WHERE zhanghu = :zhanghu AND mima = :mima LIMIT 1");
        query.bindValue(":zhanghu", zhanghu);
        query.bindValue(":mima", mima);

        if (!query.exec()) {
            qDebug() << "登录查询失败：" << query.lastError().text();
            return false;
        }
        return query.next();
    }

    //查询用户完整信息
    static QVariantMap getUserInfo(const QString& zhanghu) {
        QVariantMap info;
        QSqlDatabase db = getDbConnection();
        if (!db.isOpen()) return info;

        QSqlQuery query(db);
        query.prepare("SELECT name, sex, age, mima FROM YonghuZhanghaoANDmima WHERE zhanghu = :zhanghu LIMIT 1");
        query.bindValue(":zhanghu", zhanghu);
        if (query.exec() && query.next()) {
            // 关键：NULL 值用 isNull() 判断，返回空字符串
            info["name"] = query.value("name").isNull() ? "" : query.value("name").toString();
            info["sex"] = query.value("sex").isNull() ? "" : query.value("sex").toString(); // NULL → 空字符串
            info["age"] = query.value("age").isNull() ? 0 : query.value("age").toInt();
            info["mima"] = query.value("mima").toString();
        }
        return info;
    }

    //更新用户信息
    static bool updateUserInfo(const QString& zhanghu, const QString& name, const QString& sex, int age) {
        QSqlDatabase db = getDbConnection();
        if (!db.isOpen()) return false;

        QSqlQuery query(db);
        query.prepare("UPDATE YonghuZhanghaoANDmima SET name = :name, sex = :sex, age = :age WHERE zhanghu = :zhanghu");
        query.bindValue(":zhanghu", zhanghu);
        // 空字符串 → QVariant() → 数据库 NULL
        query.bindValue(":name", name.isEmpty() ? QVariant() : QVariant(name));
        query.bindValue(":sex", sex.isEmpty() ? QVariant() : QVariant(sex));
        query.bindValue(":age", age <= 0 ? QVariant() : QVariant(age));

        if (!query.exec()) {
            qDebug() << "更新用户信息失败：" << query.lastError().text();
            return false;
        }
        return true;
    }

    //更新密码
    static bool updatePassword(const QString& zhanghu, const QString& newPwd) {
        QSqlDatabase db = getDbConnection();
        if (!db.isOpen()) return false;

        QSqlQuery query(db);
        query.prepare("UPDATE YonghuZhanghaoANDmima SET mima = :mima WHERE zhanghu = :zhanghu");
        query.bindValue(":zhanghu", zhanghu);
        query.bindValue(":mima", newPwd);
        return query.exec();
    }
};
