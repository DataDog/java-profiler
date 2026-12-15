---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-15 11:17:41 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 99 |
| Sample Rate | 1.65/sec |
| Health Score | 103% |
| Threads | 9 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 31 |
| Sample Rate | 0.52/sec |
| Health Score | 32% |
| Threads | 10 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1797351010 59
1797351015 59
1797351020 59
1797351025 59
1797351030 59
1797351035 59
1797351040 59
1797351045 59
1797351050 59
1797351055 59
1797351060 59
1797351065 59
1797351070 59
1797351075 59
1797351080 64
1797351085 64
1797351090 64
1797351095 59
1797351100 59
1797351105 59
```
</details>

---

