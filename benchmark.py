import pandas as pd
import matplotlib.pyplot as plt

try:
    df = pd.read_csv('build/crawler_stats.csv')
except FileNotFoundError:
    print("Error: build/crawler_stats.csv not found. Run your C++ crawler first!")
    exit()

plt.style.use('ggplot') 

# TOTAL THROUGHPUT 
plt.figure(figsize=(10, 6))
plt.fill_between(df['seconds'], df['crawled'], color="skyblue", alpha=0.4)
plt.plot(df['seconds'], df['crawled'], color="Slateblue", linewidth=2)
plt.title('C++ Engine Throughput: Pages Archived', fontsize=14)
plt.xlabel('Time (Seconds)')
plt.ylabel('Documents in MongoDB')
plt.savefig('stats_total_pages.png', dpi=300)
plt.close()

# CRAWL VELOCITY (THE HEARTBEAT) 
plt.figure(figsize=(10, 6))
velocity = df['crawled'].diff() / df['seconds'].diff()
plt.plot(df['seconds'], velocity.rolling(window=10).mean(), color="crimson", linewidth=2)
plt.title('Crawler Heartbeat: Velocity (Pages/Sec)', fontsize=14)
plt.xlabel('Time (Seconds)')
plt.ylabel('Pages per Second')
plt.savefig('stats_velocity.png', dpi=300)
plt.close()

# QUEUE SATURATION
plt.figure(figsize=(10, 6))
plt.plot(df['seconds'], df['total_discovered'], label='URLs Discovered', color='gray', linestyle='--')
plt.plot(df['seconds'], df['crawled'], label='URLs Processed', color='green', linewidth=3)
plt.fill_between(df['seconds'], df['crawled'], df['total_discovered'], color='gray', alpha=0.1)
plt.title('Queue Saturation: Backlog Analysis', fontsize=14)
plt.xlabel('Time (Seconds)')
plt.ylabel('URL Count')
plt.legend()
plt.savefig('stats_queue_saturation.png', dpi=300)
plt.close()

print("Images saved: stats_total_pages.png, stats_velocity.png, stats_queue_saturation.png")
