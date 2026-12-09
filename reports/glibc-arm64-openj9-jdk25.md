---
layout: default
title: glibc-arm64-openj9-jdk25
---

## glibc-arm64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-09 10:49:39 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | openj9 |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 34 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1489 |
| Sample Rate | 24.82/sec |
| Health Score | 1551% |
| Threads | 13 |
| Allocations | 0.0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1817 |
| Sample Rate | 30.28/sec |
| Health Score | 1892% |
| Threads | 16 |
| Allocations | 0.0 |

<details>
<summary>CPU Timeline (3 unique values: 30-60 cores)</summary>

```
1796831135 30
1796831140 30
1796831145 30
1796831150 30
1796831155 30
1796831160 30
1796831165 30
1796831170 30
1796831175 30
1796831180 30
1796831185 30
1796831190 30
1796831195 30
1796831200 60
1796831205 60
1796831210 30
1796831215 30
1796831220 30
1796831225 30
1796831230 30
```
</details>

---

