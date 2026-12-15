---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-15 11:17:41 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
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
| CPU Samples | 82 |
| Sample Rate | 1.37/sec |
| Health Score | 86% |
| Threads | 8 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 7 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1797350990 59
1797350995 59
1797351000 59
1797351005 59
1797351010 59
1797351015 59
1797351020 59
1797351025 59
1797351030 59
1797351035 59
1797351040 64
1797351045 64
1797351050 64
1797351055 64
1797351060 64
1797351065 64
1797351070 64
1797351075 64
1797351080 64
1797351085 64
```
</details>

---

