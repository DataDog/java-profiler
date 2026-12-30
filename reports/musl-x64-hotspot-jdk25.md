---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-30 11:00:39 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 81 |
| CPU Cores (end) | 78 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 67 |
| Sample Rate | 1.12/sec |
| Health Score | 70% |
| Threads | 10 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 8 |
| Sample Rate | 0.13/sec |
| Health Score | 8% |
| Threads | 6 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (4 unique values: 77-81 cores)</summary>

```
1798646241 81
1798646246 81
1798646251 79
1798646256 79
1798646261 79
1798646266 79
1798646271 79
1798646276 79
1798646281 79
1798646286 79
1798646291 77
1798646296 77
1798646301 77
1798646306 77
1798646311 77
1798646316 77
1798646322 77
1798646327 79
1798646332 79
1798646337 81
```
</details>

---

