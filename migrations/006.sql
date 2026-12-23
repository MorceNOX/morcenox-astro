CREATE TABLE "themes" (
    "id"     INTEGER NOT NULL,
    "theme"  TEXT,
    "color1" INTEGER,
    "color2" INTEGER,
    PRIMARY KEY("id" AUTOINCREMENT)
);

INSERT INTO themes (id, theme, color1, color2) VALUES 
    (1, 'Creamy', 224, 225),
    (2, 'Sunset', 218, 182),
    (3, 'Cold Light', 219, 183),
    (4, 'Greeny', 194, 195),
    (5, 'Light Grey', 251, 249),
    (6, 'Sunshine', 224, 189),
    (7, 'Skin Diver', 116, 117);

ALTER TABLE profiles ADD COLUMN theme INTEGER REFERENCES themes(id);
UPDATE profiles SET theme = 1 WHERE profile = 'default';
