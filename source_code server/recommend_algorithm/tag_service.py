# tag_service.py
import json
from datetime import datetime
from DS_recommender import DeepSeekTagger
from pathlib import Path
import os
import pymysql
from dotenv import load_dotenv
load_dotenv()

class TagService:
    def __init__(self, api_key: str, data_dir: str = "data"):#data_dir是存放原始帖子数据和处理后数据的文件夹（默认是当前目录下的data文件夹）
        """初始化标签服务"""
        self.tagger = DeepSeekTagger(api_key)
        self.data_dir = Path(data_dir)
        self.data_dir.mkdir(exist_ok=True)

    def export_posts_from_db(self, output_json: str):
        """从数据库读取 post_id 和 content，写入 json 文件"""
        connection = pymysql.connect(
            host='172.20.10.8',
            port=3306,
            user='root',
            password='123456',
            database='scutalk',
            charset='utf8mb4'
        )
        try:
            with connection.cursor() as cursor:
                # 先检查是否有未处理的帖子
                cursor.execute("SELECT MIN(post_id) FROM postlist WHERE processed = 0 OR processed IS NULL")
                min_unprocessed_id = cursor.fetchone()[0]
            
                # 如果没有未处理的帖子，返回False
                if min_unprocessed_id is None:
                    print("所有帖子都已处理，无需进行操作")
                    return False
            
                # 从第一个未处理的帖子开始获取所有帖子
                cursor.execute("SELECT post_id, content, processed FROM postlist WHERE post_id >= %s ORDER BY post_id", 
                            (min_unprocessed_id,))
            
                posts = []
                for row in cursor.fetchall():
                    posts.append({
                        "post_id": row[0],
                        "content": row[1],
                        "processed": bool(row[2]) if len(row) > 2 and row[2] is not None else False
                    })
                
                # 写入 json 文件
                output_path = self.data_dir / output_json
                with open(output_path, "w", encoding="utf-8") as f:
                    json.dump(posts, f, ensure_ascii=False, indent=2)
                print(f"成功从数据库导出 {len(posts)} 条帖子数据到 {output_path}，从 post_id = {min_unprocessed_id} 开始")
                return True
        finally:
            connection.close()
    
    def process_new_posts(self, input_file: str, output_file: str):
       
        with open(self.data_dir / input_file, encoding="utf-8") as f:
            posts = json.load(f)
    
        results = []
        for post in posts:
            if not post.get("processed", False):
                tags = self.tagger.extract_tags(post["content"])
                post["processed"] = True
                results.append({
                    "post_id": post["post_id"],
                    "tags": tags,
                    "processed": post["processed"]
                })
                

        # 保存处理结果
        output_path = self.data_dir / output_file
        with open(output_path, "w", encoding="utf-8") as f:
            json.dump(results, f, ensure_ascii=False, indent=2)

        # 保存到数据库
        connection = pymysql.connect(
            host='172.20.10.8',
            port=3306,
            user='root',
            password='123456',
            database='scutalk',
            charset='utf8mb4'
        )
        try:
            with connection.cursor() as cursor:
                for item in results:
                    sql = """
                    UPDATE postlist 
                    SET tags = %s, processed = %s
                    WHERE post_id = %s
                    """
                    cursor.execute(sql, (
                        ",".join(item["tags"]),
                        item["processed"],
                        item["post_id"]
                    ))
            connection.commit()
        finally: 
            connection.close()

        # 更新原文件，将处理状态写回
        with open(self.data_dir / input_file, "w", encoding="utf-8") as f:
            json.dump(posts, f, ensure_ascii=False, indent=2)

        return results

if __name__ == "__main__":
    print("当前目录：", os.getcwd())
    print(".env 文件是否存在：", os.path.exists(".env"))
    api_key = os.getenv("DEEPSEEK_API_KEY")
    print("API KEY:", api_key)
    service = TagService(api_key)
    
    # 导出从第一个未处理帖子开始的所有帖子
    has_unprocessed = service.export_posts_from_db("raw_posts.json")
    
    # 只有当有未处理的帖子时才继续处理
    if has_unprocessed:
        results = service.process_new_posts("raw_posts.json", "post_tags.json")
        print("标签生成结果：")
        print(results)
    else:
        print("程序结束，没有需要处理的帖子")