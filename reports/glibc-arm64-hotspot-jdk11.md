---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 04:09:23 EST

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
| CPU Samples | 87 |
| Sample Rate | 1.45/sec |
| Health Score | 91% |
| Threads | 8 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 8 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797584703 30
1797584708 30
1797584713 30
1797584718 30
1797584723 30
1797584728 30
1797584733 30
1797584738 30
1797584743 30
1797584748 30
1797584753 30
1797584758 30
1797584763 30
1797584768 30
1797584774 30
1797584779 30
1797584784 30
1797584789 30
1797584794 30
1797584799 30
```
</details>

---

