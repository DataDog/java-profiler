---
layout: default
title: glibc-arm64-openj9-jdk21
---

## glibc-arm64-openj9-jdk21 - ✅ PASS

**Date:** 2026-12-09 10:49:39 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | openj9 |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 346 |
| Sample Rate | 5.77/sec |
| Health Score | 361% |
| Threads | 14 |
| Allocations | 0.0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 359 |
| Sample Rate | 5.98/sec |
| Health Score | 374% |
| Threads | 16 |
| Allocations | 0.0 |

<details>
<summary>CPU Timeline (3 unique values: 44-64 cores)</summary>

```
1796831170 47
1796831175 47
1796831180 47
1796831185 47
1796831190 47
1796831195 47
1796831200 47
1796831205 47
1796831210 47
1796831215 47
1796831220 47
1796831225 47
1796831230 47
1796831235 47
1796831240 47
1796831245 47
1796831250 47
1796831255 64
1796831260 64
1796831265 44
```
</details>

---

