---
layout: default
title: glibc-x64-hotspot-jdk8
---

## glibc-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-10 08:40:16 EST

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
| CPU Cores (start) | 80 |
| CPU Cores (end) | 85 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 173 |
| Sample Rate | 2.88/sec |
| Health Score | 180% |
| Threads | 11 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 111 |
| Sample Rate | 1.85/sec |
| Health Score | 116% |
| Threads | 16 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (3 unique values: 80-85 cores)</summary>

```
1796909659 80
1796909664 80
1796909669 80
1796909674 80
1796909679 80
1796909684 80
1796909689 80
1796909694 80
1796909699 80
1796909704 80
1796909709 80
1796909714 83
1796909719 83
1796909724 80
1796909729 80
1796909734 80
1796909739 80
1796909744 80
1796909749 80
1796909754 80
```
</details>

---

