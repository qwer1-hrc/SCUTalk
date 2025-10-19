#此程序用于添加新的帖子到 raw_posts.json 文件中（用于测试，不用打开数据库）
import json
from pathlib import Path

def add_post(content, author, date):
    file_path = Path("raw_posts.json")
    # 读取现有帖子
    if file_path.exists():
        with open(file_path, "r", encoding="utf-8") as f:
            posts = json.load(f)
    else:
        posts = []

    # 自动生成新id
    new_id = str(int(posts[-1]["id"]) + 1) if posts else "1"
    new_post = {
        "id": new_id,
        "content": content,
        "author": author,
        "date": date
    }
    posts.append(new_post)

    # 写回文件
    with open(file_path, "w", encoding="utf-8") as f:
        json.dump(posts, f, ensure_ascii=False, indent=2)

if __name__ == "__main__":
    # 示例：添加一个新帖子
    add_post("This is a new post.", "Author 3", "2023-10-03")