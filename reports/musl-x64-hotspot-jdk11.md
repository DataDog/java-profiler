---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-15 00:03:26 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 15 |
| CPU Cores (end) | 13 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 138 |
| Sample Rate | 2.30/sec |
| Health Score | 144% |
| Threads | 9 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 33 |
| Sample Rate | 0.55/sec |
| Health Score | 34% |
| Threads | 11 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (2 unique values: 13-15 cores)</summary>

```
1797310757 15
1797310762 15
1797310767 15
1797310772 15
1797310777 15
1797310782 15
1797310787 15
1797310792 15
1797310797 13
1797310802 13
1797310807 13
1797310812 13
1797310817 13
1797310822 13
1797310827 13
1797310832 13
1797310837 13
1797310842 13
1797310847 13
1797310852 13
```
</details>

---

