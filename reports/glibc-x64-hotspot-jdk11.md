---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 11:24:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 60 |
| CPU Cores (end) | 69 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 10 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 9 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (5 unique values: 60-69 cores)</summary>

```
1797610792 60
1797610797 60
1797610802 60
1797610807 60
1797610812 63
1797610817 63
1797610822 63
1797610827 63
1797610832 63
1797610837 63
1797610842 63
1797610847 63
1797610852 63
1797610857 61
1797610862 61
1797610867 61
1797610872 61
1797610877 61
1797610882 61
1797610887 61
```
</details>

---

