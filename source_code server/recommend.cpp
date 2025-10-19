#include "recommend.h"
/*
void recommend()
{
    TagLoader tag_loader;
    tag_loader.load_from_file("data/post_tags.json");

    Recommender recommender;
    recommender.initialize(tag_loader);
    
    // 以帖子ID为1的帖子作为种子，推荐5个相似帖子
    auto recommendations = recommender.recommend_by_tags(1, 5);

    // 打印推荐结果
    for (const auto& post_id : recommendations) {
        std::cout << "Recommended post: " << post_id << std::endl;
    }
    return;
}
*/

void recommend()
{
    std::cout << "开始推荐流程" << std::endl;
    TagLoader tag_loader;

    // 检查文件是否成功加载
    bool load_success = tag_loader.load_from_file("data/post_tags.json");
    if (!load_success) {
        std::cout << "错误：无法加载 post_tags.json 文件" << std::endl;
        return;
    }
    std::cout << "文件加载成功" << std::endl;

    Recommender recommender;
    recommender.initialize(tag_loader);

    // 检查用户ID=1是否存在数据
    std::cout << "检查用户ID=1的标签数据..." << std::endl;

    auto recommendations = recommender.recommend_by_tags(1, 5);
    std::cout << "推荐完成，结果数量: " << recommendations.size() << std::endl;

    if (recommendations.empty()) {
        std::cout << "推荐结果为空，可能原因：" << std::endl;
        std::cout << "1. 用户ID=1不存在" << std::endl;
        std::cout << "2. 没有足够的相似用户" << std::endl;
        std::cout << "3. 数据文件格式有问题" << std::endl;
    }
    else {
        for (const auto& post_id : recommendations) {
            std::cout << "Recommended post: " << post_id << std::endl;
        }
    }
    return;
}