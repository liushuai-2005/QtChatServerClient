-- NetDisk 建库脚本（Linux / Windows 通用）
-- 用法：mysql -uroot -p < db/schema.sql

CREATE DATABASE IF NOT EXISTS mydb2509
  DEFAULT CHARACTER SET utf8mb4
  DEFAULT COLLATE utf8mb4_general_ci;

USE mydb2509;

-- 用户表：pwd 存服务端加盐二次哈希（64 位 hex），salt 存随机盐
CREATE TABLE IF NOT EXISTS user_info (
  id     INT UNSIGNED NOT NULL AUTO_INCREMENT,
  name   VARCHAR(32)  NOT NULL,
  pwd    VARCHAR(64)  NOT NULL,
  salt   VARCHAR(64)  NOT NULL DEFAULT '',
  online TINYINT      NOT NULL DEFAULT 0,
  PRIMARY KEY (id),
  UNIQUE KEY uk_name (name)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 好友关系表：双向各存一条，查询时做 union
CREATE TABLE IF NOT EXISTS friend (
  id        INT UNSIGNED NOT NULL AUTO_INCREMENT,
  user_id   INT UNSIGNED NOT NULL,
  friend_id INT UNSIGNED NOT NULL,
  PRIMARY KEY (id),
  UNIQUE KEY uk_pair (user_id, friend_id),
  KEY idx_friend (friend_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
