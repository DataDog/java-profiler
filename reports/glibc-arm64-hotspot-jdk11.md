---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-12 00:04:21 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 89 |
| Sample Rate | 1.48/sec |
| Health Score | 92% |
| Threads | 9 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 6 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797051659 30
1797051664 30
1797051669 30
1797051674 30
1797051679 30
1797051684 30
1797051689 30
1797051694 30
1797051699 30
1797051704 30
1797051709 30
1797051714 30
1797051719 30
1797051724 30
1797051729 30
1797051734 30
1797051739 30
1797051744 30
1797051749 30
1797051754 30
```
</details>

---

