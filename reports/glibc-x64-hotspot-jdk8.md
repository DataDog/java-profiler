---
layout: default
title: glibc-x64-hotspot-jdk8
---

## glibc-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-08 16:04:46 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 80 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 157 |
| Sample Rate | 2.62/sec |
| Health Score | 164% |
| Threads | 9 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 112 |
| Sample Rate | 1.87/sec |
| Health Score | 117% |
| Threads | 14 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (6 unique values: 59-80 cores)</summary>

```
1796763624 64
1796763629 64
1796763634 61
1796763639 61
1796763644 59
1796763649 59
1796763654 59
1796763659 59
1796763664 59
1796763669 69
1796763674 69
1796763679 69
1796763684 69
1796763689 69
1796763694 69
1796763699 69
1796763704 71
1796763709 71
1796763714 71
1796763719 71
```
</details>

---

