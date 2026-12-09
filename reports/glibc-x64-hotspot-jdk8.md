---
layout: default
title: glibc-x64-hotspot-jdk8
---

## glibc-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-09 10:49:40 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 92 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1037 |
| Sample Rate | 17.28/sec |
| Health Score | 1080% |
| Threads | 11 |
| Allocations | 0.0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1151 |
| Sample Rate | 19.18/sec |
| Health Score | 1199% |
| Threads | 18 |
| Allocations | 0.0 |

<details>
<summary>CPU Timeline (3 unique values: 85-92 cores)</summary>

```
1796831160 92
1796831165 92
1796831170 92
1796831175 92
1796831180 92
1796831185 92
1796831190 92
1796831195 92
1796831200 92
1796831205 87
1796831210 87
1796831215 87
1796831220 87
1796831225 87
1796831230 87
1796831235 87
1796831240 87
1796831245 85
1796831250 85
1796831255 85
```
</details>

---

