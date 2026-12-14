---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-14 11:26:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 83 |
| CPU Cores (end) | 90 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 10 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 8 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (6 unique values: 79-90 cores)</summary>

```
1797265171 83
1797265176 83
1797265181 80
1797265186 80
1797265191 80
1797265196 80
1797265201 82
1797265206 82
1797265211 82
1797265216 79
1797265221 79
1797265226 79
1797265231 81
1797265236 81
1797265241 81
1797265246 81
1797265251 90
1797265256 90
1797265261 90
1797265266 90
```
</details>

---

