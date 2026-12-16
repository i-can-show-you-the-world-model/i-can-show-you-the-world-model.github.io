begin;

create table if not exists public.reading_papers (
  arxiv_id text primary key check (arxiv_id ~ '^([0-9]{4}\.[0-9]{4,5}|[a-z.-]+/[0-9]{7})$'),
  title text not null check (char_length(title) between 1 and 500),
  authors text not null check (char_length(authors) between 1 and 12000),
  project text check (project is null or (project ~ '^https?://' and char_length(project) <= 1500)),
  themes text[] not null check (
    cardinality(themes) between 1 and 3 and themes <@ array[
      'Active perception and exploration', 'In-context world models', 'Contextual policy adaptation'
    ]
  ),
  topics text[] not null default '{}' check (cardinality(topics) <= 22),
  archived boolean not null default false,
  created_at timestamptz not null default now()
);

alter table public.reading_papers enable row level security;
revoke all on public.reading_papers from anon, authenticated;
grant select, insert on public.reading_papers to service_role;

insert into public.reading_papers (arxiv_id, title, authors, project, themes, topics) values
('2410.13816', 'Steering Your Generalists: Improving Robotic Foundation Models via Value Guidance', 'Mitsuhiko Nakamoto, Oier Mees, Aviral Kumar, Sergey Levine', null, array['Contextual policy adaptation'], array['Test-time policy steering','Vision-language-action models']),
('2411.12633', 'Instant Policy: In-Context Imitation Learning via Graph Diffusion', 'Vitalis Vosylius, Edward Johns', 'https://www.robot-learning.uk/instant-policy', array['Contextual policy adaptation'], array['Learning from demonstrations','Test-time learning and adaptation']),
('2506.09985', 'V-JEPA 2: Self-Supervised Video Models Enable Understanding, Prediction and Planning', 'Mido Assran et al.', null, array['In-context world models'], array['Action-conditioned prediction','Learning from observation and video']),
('2004.05155', 'Learning to Explore using Active Neural SLAM', 'Devendra Singh Chaplot, Dhiraj Gandhi, Saurabh Gupta, Abhinav Gupta, Ruslan Salakhutdinov', null, array['Active perception and exploration'], array['Active perception','Information gain and exploration']),
('2607.20653', 'PhysCoRe: Physics-Corrected Residual World Models for Material-Aware Deformable Dynamics', 'Haocheng Yin, Shuohan Tao, Yongsheng Chen, Lu Gan', 'https://lunarlab-gatech.github.io/PhysCoRe-website/', array['In-context world models'], array['Action-conditioned prediction','Contact-rich manipulation'])
on conflict (arxiv_id) do nothing;

commit;
