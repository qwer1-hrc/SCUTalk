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

if __name__ == "__main__":
    print("开始测试数据库连接...")
    try:
        # 创建TagService实例，你可以传入任意字符串作为API密钥，因为测试连接时不需要调用API
        service = TagService("test_api_key") 
        
        # 尝试导出数据，这会测试数据库连接
        result = service.export_posts_from_db("raw_posts.json")
        
        if result:
            print("数据库连接测试成功！能够查询和获取数据。")
        else:
            print("数据库连接成功，但所有帖子都已处理。")
    except Exception as e:
        print(f"数据库连接测试失败：{e}")