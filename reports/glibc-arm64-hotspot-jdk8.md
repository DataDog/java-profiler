---
layout: default
title: glibc-arm64-hotspot-jdk8
---

## glibc-arm64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-09 10:49:39 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 805 |
| Sample Rate | 13.42/sec |
| Health Score | 839% |
| Threads | 13 |
| Allocations | 0.0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 885 |
| Sample Rate | 14.75/sec |
| Health Score | 922% |
| Threads | 15 |
| Allocations | 0.0 |

<details>
<summary>CPU Timeline (2 unique values: 47-64 cores)</summary>

```
1796831135 47
1796831140 47
1796831145 47
1796831150 47
1796831155 47
1796831160 47
1796831165 47
1796831170 47
1796831175 47
1796831180 47
1796831185 64
1796831190 64
1796831195 64
1796831200 64
1796831205 64
1796831210 64
1796831215 64
1796831220 64
1796831225 64
1796831230 64
```
</details>

---

