import pandas as pd
import matplotlib.pyplot as plt

# load crawler stats from csv
try:
    df = pd.read_csv('build/crawler_stats.csv')
except FileNotFoundError:
    print("error: build/crawler_stats.csv not found. run your c++ crawler first!")
    exit()

plt.style.use('ggplot') 

# total throughput: cumulative pages crawled over time
plt.figure(figsize=(10, 6))
plt.fill_between(df['seconds'], df['crawled'], color="skyblue", alpha=0.4)
plt.plot(df['seconds'], df['crawled'], color="Slateblue", linewidth=2)
plt.title('C++ Engine Throughput: Pages Archived', fontsize=14)
plt.xlabel('Time (Seconds)')
plt.ylabel('Documents in MongoDB')
plt.savefig('stats_total_pages.png', dpi=300)
plt.close()

# crawl velocity: pages processed per second
plt.figure(figsize=(10, 6))
velocity = df['crawled'].diff() / df['seconds'].diff()

# smooth noisy data with rolling average
plt.plot(df['seconds'], velocity.rolling(window=10).mean(),
         color="crimson", linewidth=2)

plt.title('Crawler Heartbeat: Velocity (Pages/Sec)', fontsize=14)
plt.xlabel('Time (Seconds)')
plt.ylabel('Pages per Second')
plt.savefig('stats_velocity.png', dpi=300)
plt.close()

# queue saturation: discovered vs processed urls
plt.figure(figsize=(10, 6))
plt.plot(df['seconds'], df['total_discovered'],
         label='URLs Discovered', color='gray', linestyle='--')

plt.plot(df['seconds'], df['crawled'],
         label='URLs Processed', color='green', linewidth=3)

# shaded area shows backlog (queue pressure)
plt.fill_between(df['seconds'], df['crawled'], df['total_discovered'],
                 color='gray', alpha=0.1)

plt.title('Queue Saturation: Backlog Analysis', fontsize=14)
plt.xlabel('Time (Seconds)')
plt.ylabel('URL Count')
plt.legend()
plt.savefig('stats_queue_saturation.png', dpi=300)
plt.close()

# discovery rate: new urls found per second
plt.figure(figsize=(10, 6))
discovery_velocity = df['total_discovered'].diff() / df['seconds'].diff()

# smooth with rolling average
plt.plot(df['seconds'],
         discovery_velocity.rolling(window=10).mean(),
         color="darkorange", linewidth=2)

plt.title('Frontier Explosion: URL Discovery Rate', fontsize=14)
plt.xlabel('Time (Seconds)')
plt.ylabel('New URLs Discovered per Second')
plt.savefig('stats_discovery_rate.png', dpi=300)
plt.close()

