from dotenv import load_dotenv
load_dotenv()
import requests
import json
from typing import List
from dotenv import load_dotenv
import os

class DeepSeekTagger:
    
    tag_library=["闲置", "运动", "足球", "篮球", "羽毛球", "场地","捞人","约球","演唱会","拼车","旅游","求职","招聘","二手交易","求助","票","活动","聚会","学习","考试","面试","租房","合租","房屋买卖","家居家电","数码产品","手机配件","电脑配件","游戏设备","情感","人生","生活","成长","思考"]
    
    def __init__(self, api_key: str):
        self.api_url = "https://api.deepseek.com/v1/chat/completions"
        self.headers = {
            "Content-Type": "application/json",
            "Authorization": f"Bearer {api_key}"
        }
        
    def _call_api(self, prompt: str, content: str) -> List[str]:
        payload = {
            "model": "deepseek-chat",
            "messages": [
                {"role": "system", "content": "你是一个贴子内容分析助手，请严格只从标签库中选择标签1-3个标签，标签必须与标签库中的完全一致，不要自创标签。"},
                {"role": "user", "content": content}
            ],
            "temperature": 0.3,
            "max_tokens": 50
        }
        
        response = requests.post(
            self.api_url,
            headers=self.headers,
            json=payload, 
            timeout=10
        )
        response.raise_for_status()
        return response.json()
    
    def extract_tags(self, content: str, max_tags=3) -> List[str]:
        tag_library = [t.strip() for t in self.tag_library]
        tag_str = ", ".join(tag_library)
        prompt = (
            f"你是一个贴吧内容分析助手。请严格只从标签库中选择标签，标签必须完全一致，不要自创标签，提取最多{max_tags}个最相关的标签，用逗号分隔：\n"
            f"标签库：{tag_str}\n"
            f"内容：{content}\n"
            "只返回标签名称，用逗号分隔。"
    )
        try:
            result = self._call_api(prompt, content)
            print("DeepSeek API 返回：", result)
            raw_tags = result["choices"][0]["message"]["content"]
            tags = []
            for lib_tag in tag_library:#使用模糊匹配，让大模型生成的标签与标签库中的标签进行匹配，若匹配成功，则将其添加到标签列表中
                for tag in raw_tags.split(","):
                    if lib_tag in tag.strip():
                        tags.append(lib_tag)
        # 去重并限制数量
            return list(dict.fromkeys(tags))[:max_tags]
        except Exception as e:
            print(f"Error calling DeepSeek API: {e}")
            return []
    
    def recommend_similar_posts(self, seed_post: dict, existing_posts: list, top_n=3) -> List[dict]:
        """基于内容相似性推荐帖子"""
        prompt = (
            f"根据以下种子帖子内容，从候选帖子列表中推荐{top_n}个最相似的帖子。"
            "只返回帖子ID列表，用逗号分隔。\n"
            f"种子帖子: {seed_post['content']}\n"
            "候选帖子:\n" + 
            "\n".join([f"{p['id']}: {p['content'][:100]}..." for p in existing_posts])
        )
        
        try:
            result = self._call_api(prompt, "")
            recommended_ids = [
                int(id_str.strip()) 
                for id_str in result["choices"][0]["message"]["content"].split(",")
            ]
            return [p for p in existing_posts if p["id"] in recommended_ids][:top_n]
        except Exception as e:
            print(f"Recommendation error: {e}")
            return []