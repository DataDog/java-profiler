---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-14 10:33:46 EST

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
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 117 |
| Sample Rate | 1.95/sec |
| Health Score | 122% |
| Threads | 10 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 9 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (4 unique values: 83-96 cores)</summary>

```
1797262100 83
1797262105 83
1797262110 83
1797262115 83
1797262120 83
1797262125 83
1797262130 83
1797262135 85
1797262140 85
1797262145 85
1797262150 85
1797262155 85
1797262160 85
1797262165 85
1797262170 85
1797262175 85
1797262180 85
1797262185 85
1797262190 94
1797262195 94
```
</details>

---

