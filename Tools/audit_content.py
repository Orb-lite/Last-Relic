import os, csv
root = 'Content'
rows = []
for dp, _, fs in os.walk(root):
    for f in fs:
        p = os.path.join(dp, f)
        rows.append((p, os.path.getsize(p) / 1048576, os.path.splitext(f)[1]))
rows.sort(key=lambda x: x[1], reverse=True)
with open('Tools/content_audit.csv', 'w', newline='', encoding='utf-8') as fh:
    w = csv.writer(fh)
    w.writerow(['path', 'size_mb', 'extension'])
    w.writerows((p, round(s, 2), e) for p, s, e in rows[:50])
print('OK', len(rows), 'archivos')
