CREATE TABLE IF NOT EXISTS cpponly_sessions (
    id VARCHAR(128) NOT NULL PRIMARY KEY,
    payload MEDIUMTEXT NOT NULL,
    expires_at DATETIME NOT NULL,
    INDEX cpponly_sessions_expires_at (expires_at)
);
