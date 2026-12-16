const sensing = "Active perception and exploration";
const models = "In-context world models";
const adaptation = "Contextual policy adaptation";

// Keep lookup metadata for the former example without adding it to the board.
export const lookupOnlyPapers = [
  {
    title: "Wiggle and Go! System Identification for Zero-Shot Dynamic Rope Manipulation",
    shortTitle: "Wiggle and Go!",
    authors: "Arthur Jakobsson, Abhinav Mahajan, Karthik Pullalarevu, Krishna Suresh, Yunchao Yao, Yuemin Mao, Bardienus Duisterhof, Shahram Najam Syed, Jeffrey Ichnowski",
    link: "https://arxiv.org/abs/2604.22102",
    project: "https://wiggleandgo.github.io/"
  }
];

export const starterPapers = [
  {
    title: "PhysCoRe: Physics-Corrected Residual World Models for Material-Aware Deformable Dynamics",
    shortTitle: "PhysCoRe",
    authors: "Haocheng Yin, Shuohan Tao, Yongsheng Chen, Lu Gan",
    link: "https://arxiv.org/abs/2607.20653",
    project: "https://lunarlab-gatech.github.io/PhysCoRe-website/",
    themes: [models],
    topics: ["Action-conditioned prediction", "Contact-rich manipulation"]
  },
  {
    title: "Learning to Explore using Active Neural SLAM",
    authors: "Devendra Singh Chaplot, Dhiraj Gandhi, Saurabh Gupta, Abhinav Gupta, Ruslan Salakhutdinov",
    link: "https://arxiv.org/abs/2004.05155",
    themes: [sensing],
    topics: ["Active perception", "Information gain and exploration"]
  },
  {
    title: "V-JEPA 2: Self-Supervised Video Models Enable Understanding, Prediction and Planning",
    shortTitle: "V-JEPA 2",
    authors: "Mido Assran et al.",
    link: "https://arxiv.org/abs/2506.09985",
    themes: [models],
    topics: ["Action-conditioned prediction", "Learning from observation and video"]
  },
  {
    title: "Instant Policy: In-Context Imitation Learning via Graph Diffusion",
    shortTitle: "Instant Policy",
    authors: "Vitalis Vosylius, Edward Johns",
    link: "https://arxiv.org/abs/2411.12633",
    project: "https://www.robot-learning.uk/instant-policy",
    themes: [adaptation],
    topics: ["Learning from demonstrations", "Test-time learning and adaptation"]
  },
  {
    title: "Steering Your Generalists: Improving Robotic Foundation Models via Value Guidance",
    shortTitle: "Steering Your Generalists",
    authors: "Mitsuhiko Nakamoto, Oier Mees, Aviral Kumar, Sergey Levine",
    link: "https://arxiv.org/abs/2410.13816",
    themes: [adaptation],
    topics: ["Test-time policy steering", "Vision-language-action models"]
  }
];
